/*
 Copyright (C) 2026  buzzyc (fork of TonexOneController by Greg Smith)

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

#include "sdkconfig.h"

#if CONFIG_TONEX_CONTROLLER_OPENRIG_CONTROLLER && !CONFIG_TONEX_CONTROLLER_DISPLAY_SMALL

#include "openrig_ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_app_desc.h"
#include "esp_timer.h"
#include "lvgl.h"

#include "control.h"
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
#include "wifi_config.h"
#endif
#include "openrig_buttons.h"
#include "openrig_catalog.h"
#include "openrig_diag.h"
#include "openrig_icons.h"
#include "openrig_lang.h"
#include "openrig_skins.h"
#include "openrig_usb.h"

LV_FONT_DECLARE(openrig_font_note);
LV_FONT_DECLARE(openrig_font_number);
LV_FONT_DECLARE(openrig_font_name);
LV_FONT_DECLARE(openrig_bold_160);
LV_FONT_DECLARE(openrig_bold_62);
LV_FONT_DECLARE(openrig_bold_52);
LV_FONT_DECLARE(openrig_bold_44);
LV_FONT_DECLARE(openrig_bold_36);
LV_FONT_DECLARE(openrig_bold_28);
LV_FONT_DECLARE(openrig_bold_22);
LV_FONT_DECLARE(openrig_bold_18);
LV_FONT_DECLARE(openrig_medium_16);

#define OPENRIG_UI_REFRESH_MS       20
// Black with one orange. The panel shows 5-6-5 bits: the dark colours are exact in it, others would look tinted.
#define OPENRIG_UI_COLOR_BG         0x000000
#define OPENRIG_UI_COLOR_PANEL      0x211C18
#define OPENRIG_UI_COLOR_ACCENT     0xE8743B
#define OPENRIG_UI_COLOR_VOLUME     0xA44D22
#define OPENRIG_UI_COLOR_TEXT       0xFFFFFF
#define OPENRIG_UI_COLOR_MUTED      0xB5AEA5
#define OPENRIG_UI_COLOR_IN_TUNE    0x4CD17A
#define OPENRIG_UI_COLOR_WARN       0xF2B13C
#define OPENRIG_UI_COLOR_ERR        0xF04438
#define OPENRIG_UI_COLOR_EMPTY      0x100C08
#define OPENRIG_UI_COLOR_TEXT_OFF   0x8C867B
#define OPENRIG_UI_COLOR_ICON_OFF   0x5A554A
#define OPENRIG_UI_COLOR_LINE       0x393029
#define OPENRIG_UI_COLOR_BT         0x4DA3FF
#define OPENRIG_UI_COLOR_WIFI_ON    0x3CCF6E     // a phone is connected
#define OPENRIG_UI_COLOR_WIFI_WAIT  0xB8B2A8     // on, waiting for a phone
#define OPENRIG_UI_VIEW_HEIGHT      424
#define OPENRIG_UI_NAV_Y            428
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
// no looper: five pages, and the padlock right of them
#define OPENRIG_UI_NAV_WIDTH        146
#else
#define OPENRIG_UI_NAV_WIDTH        122
#endif
#define OPENRIG_UI_NAME_X           326
#define OPENRIG_UI_NAME_WIDTH       468
#define OPENRIG_UI_NAME_HEIGHT      196
#define OPENRIG_UI_BLOCK_NAME_WIDTH 102
#define OPENRIG_UI_TUNER_CX         400
#define OPENRIG_UI_TUNER_CY         450
#define OPENRIG_UI_TUNER_RADIUS     314
#define OPENRIG_UI_TUNER_TICKS      41          // 2.5 cents apart
#define OPENRIG_UI_TUNER_SWEEP      100
#define OPENRIG_UI_TUNER_NEEDLE_IN  262
#define OPENRIG_UI_TUNER_NEEDLE_OUT 330
#define OPENRIG_UI_CENTS_RANGE      50
#define OPENRIG_UI_IN_TUNE_CENTS    3
#define OPENRIG_UI_CLOSE_CENTS      15
#define OPENRIG_UI_VIEW_COUNT       6
#define OPENRIG_UI_STAGE_KNOBS      5       // the first ones of tone_knob_def
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
#define OPENRIG_UI_TONE_KNOB_COUNT  7
#define OPENRIG_UI_CHOICE_COUNT     0
#else
#define OPENRIG_UI_TONE_KNOB_COUNT  5
#define OPENRIG_UI_CHOICE_COUNT     7
#endif
#define OPENRIG_UI_PEDAL_PAGES      2
#define OPENRIG_UI_PICKER_CARDS     9
#define OPENRIG_UI_PRESET_TILES     6
#define OPENRIG_UI_PRESET_PAGES     ((OPENRIG_PRESET_COUNT + OPENRIG_UI_PRESET_TILES - 1) / OPENRIG_UI_PRESET_TILES)
#define OPENRIG_UI_SKIN_NOT_SHOWN   0xFE
#define OPENRIG_UI_NOTHING_SHOWN    0xFF
#define OPENRIG_UI_CHAIN_LARGE_MAX  8
#define OPENRIG_UI_CHAIN_MEDIUM_MAX 11
#define OPENRIG_UI_CHAIN_HEIGHT     112
#define OPENRIG_UI_GLOBAL_SLIDER_COUNT 3
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
#define OPENRIG_UI_GLOBAL_TOGGLE_COUNT 4
#else
#define OPENRIG_UI_GLOBAL_TOGGLE_COUNT 6
#endif
#define OPENRIG_UI_DRAG_START       10      // pixels before a touch moves a bar

// The large slider on Stage, for the tone value that was tapped
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
// over the number, the name and the amp, the full width
#define OPENRIG_UI_EDIT_Y           0
#define OPENRIG_UI_EDIT_HEIGHT      192
#define OPENRIG_UI_EDIT_WIDTH       560
#define OPENRIG_UI_EDIT_STEP_Y      112
#define OPENRIG_UI_EDIT_STEP_H      64
// the tone values on Stage
#define OPENRIG_UI_METER_X          20
#define OPENRIG_UI_METER_Y          200
#define OPENRIG_UI_METER_STEP       152
#define OPENRIG_UI_METER_WIDTH      144
// the chain on Stage: tiles of one size, a picture in each, the model under it
#define OPENRIG_UI_CHAIN_Y          292
#define OPENRIG_UI_TILE_WIDTH       86
#define OPENRIG_UI_TILE_HEIGHT      108
// the amp, top right, as large as the space allows
#define OPENRIG_UI_AMP_X            418
#define OPENRIG_UI_AMP_Y            28
#define OPENRIG_UI_AMP_W            378
#define OPENRIG_UI_AMP_H            132
// the name and the lines under it, between the number and the amp
#define OPENRIG_UI_TEXT_X           230
#define OPENRIG_UI_NAME_W           184
// a preset change: number and name come in from its side, the number lights up
#define OPENRIG_UI_SLIDE_MS         170
#define OPENRIG_UI_SLIDE_PX         28
#define OPENRIG_UI_FLASH_MS         420
#else
#define OPENRIG_UI_EDIT_HEIGHT      242
#define OPENRIG_UI_EDIT_WIDTH       284
#define OPENRIG_UI_EDIT_STEP_Y      104
#define OPENRIG_UI_EDIT_STEP_H      128
#define OPENRIG_UI_METER_X          (OPENRIG_UI_NAME_X - 1)
#define OPENRIG_UI_METER_Y          242
#define OPENRIG_UI_METER_STEP       94
#define OPENRIG_UI_METER_WIDTH      88
#endif
#define OPENRIG_UI_EDIT_EDGE        6
#define OPENRIG_UI_EDIT_CLOSE_MS    4000    // without a touch
#define OPENRIG_UI_TAP_RANGE        24      // a finger that moved further did not tap
#define OPENRIG_UI_LOCK_HOLD_MS     800
#define OPENRIG_UI_ACTION_TILES     16
#define OPENRIG_UI_ACTION_PAGES     3
#define OPENRIG_UI_BOUND_LABELS     64
#define OPENRIG_PARAM_GAIN          14
#define OPENRIG_PARAM_BASS          15
#define OPENRIG_PARAM_MID           16
#define OPENRIG_PARAM_TREBLE        17
#define OPENRIG_PARAM_VOLUME        18
#define OPENRIG_PARAM_BYPASS        19
#define OPENRIG_PARAM_COLOUR        21
#define OPENRIG_PARAM_VOL_FOLLOWS_KNOB 23
#define OPENRIG_PARAM_HP_BOOST      24
#define OPENRIG_PARAM_INPUT_TRIM    25
#define OPENRIG_PARAM_FOOTSWITCH    26
#define OPENRIG_PARAM_SLOT_A        27
#define OPENRIG_PARAM_SLOT_B        28
#define OPENRIG_PARAM_TRAILS        29
#define OPENRIG_PARAM_TUNER_MUTE    32
#define OPENRIG_PARAM_HOLD_ACTION   34
#define OPENRIG_PARAM_KILL_DRY      36
#define OPENRIG_PARAM_USB_OUT       37
#define OPENRIG_PARAM_PHONES_OUT    38
#define OPENRIG_PARAM_LIMITER       42
#define OPENRIG_PARAM_LIMITER_CEIL  43
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
#include "tonex_link.h"
#endif

enum OpenRigView
{
    OPENRIG_VIEW_STAGE,
    OPENRIG_VIEW_PRESETS,
    OPENRIG_VIEW_BLOCKS,
    OPENRIG_VIEW_TONE,
    OPENRIG_VIEW_LOOPER,
    OPENRIG_VIEW_GLOBAL
};

enum OpenRigSliderKind
{
    OPENRIG_SLIDER_BLOCK,
    OPENRIG_SLIDER_GLOBAL,
    OPENRIG_SLIDER_TONE,
    OPENRIG_SLIDER_LOOP
};

enum OpenRigGlobalFormat
{
    OPENRIG_FORMAT_PERCENT,
    OPENRIG_FORMAT_INPUT_TRIM,
    OPENRIG_FORMAT_LIMITER_CEILING,
    OPENRIG_FORMAT_MASTER,              // -40 to +3 dB
    OPENRIG_FORMAT_BPM                  // 40 to 240
};

typedef struct
{
    uint8_t parameter;
    uint8_t format;
    uint8_t text;
} OpenRigGlobalSlider;

typedef struct
{
    uint8_t parameter;
    const char* name;
} OpenRigToneKnob;

typedef struct
{
    uint8_t parameter;
    uint8_t text;
    uint8_t on_text;
    uint8_t off_text;
} OpenRigGlobalToggle;

// A value from 0 to 127 as a filled bar. It follows a vertical drag from where it was, so that a
// touch alone never changes it.
typedef struct
{
    lv_obj_t* box;
    lv_coord_t filled;
    lv_obj_t* name;
    lv_obj_t* value;
    uint32_t color;
    lv_coord_t start_y;
    uint8_t kind;
    uint8_t id;
    uint8_t known;
    uint8_t shown;
    uint8_t start_value;
    uint8_t dragging;
} OpenRigBar;

// What a block tile shows now
typedef struct
{
    uint8_t id;
    uint8_t category;
    uint8_t model;
    uint8_t on;
} OpenRigTile;

static const char* const note_name[12] =
{
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};

static const uint8_t view_name[OPENRIG_UI_VIEW_COUNT] =
{
    TR_NAV_STAGE, TR_NAV_PRESETS, TR_NAV_BLOCKS, TR_NAV_TONE, TR_NAV_LOOPER, TR_NAV_PEDAL
};

typedef struct
{
    uint8_t category;
    uint8_t icon;
    uint32_t color;
    const char* short_name;
} OpenRigCategoryStyle;

// One colour per effect family, so a block reads the same on Stage, Blocks and in the editor.
static const OpenRigCategoryStyle category_style[] =
{
    { 1, OPENRIG_ICON_GATE, 0x9AA5B1, "Gate" },
    { 2, OPENRIG_ICON_COMP, 0x2EC4B6, "Comp" },
    { 3, OPENRIG_ICON_DRIVE, 0xF5A524, "Drive" },
    { 4, OPENRIG_ICON_EQ, 0x8B9DFF, "EQ" },
    { 5, OPENRIG_ICON_FILTER, 0x7ED957, "Filter" },
    { 6, OPENRIG_ICON_MOD1, 0xB46CFF, "Mod" },
    { 7, OPENRIG_ICON_MOD2, 0xD36CFF, "Mod" },
    { 8, OPENRIG_ICON_PITCH, 0xFF6FB5, "Pitch" },
    { 9, OPENRIG_ICON_DELAY, 0x2FA8FF, "Delay" },
    { 10, OPENRIG_ICON_REVERB, 0x5B7CFF, "Reverb" },
    { 11, OPENRIG_ICON_ACOUSTIC, 0xD8B26E, "Acous" },
    { 12, OPENRIG_ICON_FREEZE, 0x9EE7FF, "Freeze" },
    { 13, OPENRIG_ICON_BOOST, 0xFF7A45, "Boost" },
    { 14, OPENRIG_ICON_FEEDBACK, 0xFF5C8A, "Fdbk" },
    { 15, OPENRIG_ICON_EQ, 0x5FD0E8, "DynEQ" },
    { 32, OPENRIG_ICON_AMP, 0xFF5B4D, "Amp" },
    { 33, OPENRIG_ICON_CAB, 0xC08457, "Cab" },
};

static const OpenRigCategoryStyle unknown_category_style =
{
    0, OPENRIG_ICON_UNKNOWN, OPENRIG_UI_COLOR_MUTED, "?"
};

// Pedal-wide settings from the public OpenRig parameter table (sysex-protocol.md 4.3).
static const OpenRigGlobalSlider global_slider_def[OPENRIG_UI_GLOBAL_SLIDER_COUNT] =
{
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    { TONEX_LINK_PARAM_INPUT_TRIM, OPENRIG_FORMAT_INPUT_TRIM, TR_INPUT_TRIM },
    { TONEX_LINK_PARAM_MASTER, OPENRIG_FORMAT_MASTER, TR_MASTER_VOLUME },
    { TONEX_LINK_PARAM_BPM, OPENRIG_FORMAT_BPM, TR_BPM },
};
#else
    { OPENRIG_PARAM_INPUT_TRIM, OPENRIG_FORMAT_INPUT_TRIM, TR_INPUT_TRIM },
    { OPENRIG_PARAM_HP_BOOST, OPENRIG_FORMAT_PERCENT, TR_PHONES_BOOST },
    { OPENRIG_PARAM_LIMITER_CEIL, OPENRIG_FORMAT_LIMITER_CEILING, TR_LIMITER_CEILING },
};
#endif

static const OpenRigGlobalToggle global_toggle_def[OPENRIG_UI_GLOBAL_TOGGLE_COUNT] =
{
    // first: the Tone page switches it as toggle 0
    { OPENRIG_PARAM_BYPASS, TR_T_BYPASS, TR_BYPASSED, TR_ACTIVE },
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    { TONEX_LINK_PARAM_CAB_SIM, TR_CAB_SIM, TR_ON, TR_OFF },
    { TONEX_LINK_PARAM_DIRECT_MONITOR, TR_DIRECT_MONITOR, TR_ON, TR_OFF },
    { TONEX_LINK_PARAM_TEMPO_GLOBAL, TR_TEMPO_SOURCE, TR_GLOBAL, TR_PRESET },
};
#else
    // Off: Volume is saved per preset. On: Volume follows the pedal knob for every preset.
    { OPENRIG_PARAM_VOL_FOLLOWS_KNOB, TR_VOLUME_SOURCE, TR_KNOB, TR_PRESET },
    { OPENRIG_PARAM_TRAILS, TR_TRAILS, TR_ON, TR_OFF },
    { OPENRIG_PARAM_TUNER_MUTE, TR_TUNER_MUTE, TR_ON, TR_OFF },
    { OPENRIG_PARAM_KILL_DRY, TR_KILL_DRY, TR_ON, TR_OFF },
    { OPENRIG_PARAM_LIMITER, TR_LIMITER, TR_ON, TR_OFF },
};
#endif

// The knobs of the pedal itself, saved with the preset. Named as on the pedal in every language.
static const OpenRigToneKnob tone_knob_def[OPENRIG_UI_TONE_KNOB_COUNT] =
{
    { OPENRIG_PARAM_GAIN, "Gain" },
    { OPENRIG_PARAM_BASS, "Bass" },
    { OPENRIG_PARAM_MID, "Mid" },
    { OPENRIG_PARAM_TREBLE, "Treble" },
    { OPENRIG_PARAM_VOLUME, "Volume" },
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    // on the Tone page only
    { TONEX_LINK_PARAM_PRESENCE, "Presence" },
    { TONEX_LINK_PARAM_DEPTH, "Depth" },
#endif
};

// Settings with a list of values. "send" is what SET_PARAM gets, "upto" the highest value that
// the pedal reports for the choice.
typedef struct
{
    const char* name;           // NULL: "text" instead
    uint8_t text;
    uint8_t send;
    uint8_t upto;
} OpenRigChoiceValue;

typedef struct
{
    uint8_t parameter;
    uint8_t count;              // 0: a preset slot
    uint8_t text;
    uint8_t numbered;           // shown as a number from 1
    OpenRigChoiceValue value[5];
} OpenRigChoice;

#if !CONFIG_TONEX_CONTROLLER_IK_STAGE
static const OpenRigChoice choice_def[OPENRIG_UI_CHOICE_COUNT] =
{
    { OPENRIG_PARAM_FOOTSWITCH, 5, TR_C_FOOTSWITCH, 0,
      { { "A/B", 0, 0, 29 }, { "Stomp", 0, 45, 59 }, { NULL, TR_V_CYCLE, 74, 87 }, { "Looper", 0, 100, 113 },
        { "Pedalboard", 0, 127, 127 } } },
    { OPENRIG_PARAM_SLOT_A, 0, TR_C_PRESET_A, 0, { { NULL, 0, 0, 0 } } },
    { OPENRIG_PARAM_SLOT_B, 0, TR_C_PRESET_B, 0, { { NULL, 0, 0, 0 } } },
    { OPENRIG_PARAM_HOLD_ACTION, 2, TR_C_HOLD, 0, { { NULL, TR_A_TUNER, 0, 63 }, { "Bypass", 0, 127, 127 } } },
    { OPENRIG_PARAM_PHONES_OUT, 4, TR_C_PHONES, 0,
      { { NULL, TR_V_STEREO_AMP, 0, 0 }, { NULL, TR_V_AMP_DRY, 1, 1 }, { NULL, TR_V_STEREO_DRY, 2, 2 },
        { NULL, TR_V_OFF, 3, 127 } } },
    { OPENRIG_PARAM_USB_OUT, 4, TR_C_USB, 0,
      { { NULL, TR_V_STEREO_AMP, 0, 0 }, { NULL, TR_V_AMP_DRY, 1, 1 }, { NULL, TR_V_STEREO_DRY, 2, 2 },
        { NULL, TR_V_OFF, 3, 127 } } },
    { OPENRIG_PARAM_COLOUR, 8, TR_C_COLOUR, 1, { { NULL, 0, 0, 0 } } },
};
#endif

typedef struct
{
    uint8_t action;
    const char* name;           // NULL: "text" instead
    uint8_t text;
} OpenRigActionName;

static const OpenRigActionName command_name[] =
{
    { OPENRIG_ACTION_NEXT, NULL, TR_A_NEXT },
    { OPENRIG_ACTION_PREVIOUS, NULL, TR_A_PREVIOUS },
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    { OPENRIG_ACTION_BYPASS, "Bypass", 0 },
#else
    { OPENRIG_ACTION_TUNER, NULL, TR_A_TUNER },
    { OPENRIG_ACTION_BYPASS, "Bypass", 0 },
    { OPENRIG_ACTION_FREEZE, "Freeze", 0 },
    { OPENRIG_ACTION_LOOPER_TAP, NULL, TR_A_LOOPER_TAP },
    { OPENRIG_ACTION_LOOPER_STOP, NULL, TR_A_LOOPER_STOP },
    { OPENRIG_ACTION_LOOPER_CLEAR, NULL, TR_A_LOOPER_CLEAR },
#endif
    { OPENRIG_ACTION_NONE, NULL, TR_A_NONE },
};

// On / off of an effect
static const OpenRigActionName effect_name[] =
{
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    { OPENRIG_ACTION_EFFECT + 9, "Delay", 0 },
    { OPENRIG_ACTION_EFFECT + 10, "Reverb", 0 },
    { OPENRIG_ACTION_EFFECT + 6, NULL, TR_E_MODULATION },
    { OPENRIG_ACTION_EFFECT + 2, NULL, TR_E_COMPRESSOR },
    { OPENRIG_ACTION_EFFECT + 1, NULL, TR_E_GATE },
    { OPENRIG_ACTION_EFFECT + 32, NULL, TR_E_AMP },
    { OPENRIG_ACTION_EFFECT + 33, NULL, TR_E_CAB },
#else
    { OPENRIG_ACTION_EFFECT + 3, "Drive", 0 },
    { OPENRIG_ACTION_EFFECT + 13, "Boost / Fuzz", 0 },
    { OPENRIG_ACTION_EFFECT + 9, "Delay", 0 },
    { OPENRIG_ACTION_EFFECT + 10, "Reverb", 0 },
    { OPENRIG_ACTION_EFFECT + 6, NULL, TR_E_MODULATION },
    { OPENRIG_ACTION_EFFECT + 2, NULL, TR_E_COMPRESSOR },
    { OPENRIG_ACTION_EFFECT + 4, "EQ", 0 },
    { OPENRIG_ACTION_EFFECT + 5, NULL, TR_E_FILTER },
    { OPENRIG_ACTION_EFFECT + 8, "Pitch", 0 },
    { OPENRIG_ACTION_EFFECT + 1, NULL, TR_E_GATE },
    { OPENRIG_ACTION_EFFECT + 14, "Feedbacker", 0 },
    { OPENRIG_ACTION_EFFECT + 11, NULL, TR_E_ACOUSTIC },
    { OPENRIG_ACTION_EFFECT + 15, "Dynamic EQ", 0 },
    { OPENRIG_ACTION_EFFECT + 32, NULL, TR_E_AMP },
    { OPENRIG_ACTION_EFFECT + 33, NULL, TR_E_CAB },
#endif
};

static const uint8_t action_page_name[OPENRIG_UI_ACTION_PAGES] = { TR_TAB_COMMANDS, TR_NAV_BLOCKS, TR_NAV_PRESETS };
static const uint8_t switch_name[OPENRIG_BUTTON_PROGRAM] =
{
    TR_LEFT_PRESS, TR_LEFT_HOLD, TR_RIGHT_PRESS, TR_RIGHT_HOLD
};

static const uint8_t loop_state_name[4] = { TR_L_EMPTY, TR_L_RECORDING, TR_L_PLAYING, TR_L_MUTED };
// what a tap does next (sysex-protocol.md 4.7, op 2)
static const uint8_t loop_tap_name[4] = { TR_L_RECORD, TR_L_PLAY, TR_L_MUTE, TR_L_UNMUTE };

// Which switched off effects fill the free places on Stage, most wanted first (categories)
static const uint8_t stage_priority[] = { 9, 10, 3, 13, 6, 7, 2, 4, 5, 8, 12, 14, 1, 15, 11, 33, 32 };

static lv_obj_t* stage_panel;
static lv_obj_t* preset_panel;
static lv_obj_t* blocks_panel;
static lv_obj_t* global_panel;
static lv_obj_t* global_page[OPENRIG_UI_PEDAL_PAGES];
static lv_obj_t* tone_panel;
static lv_obj_t* looper_panel;
static lv_obj_t* block_editor_panel;
static lv_obj_t* picker_panel;
static lv_obj_t* tuner_panel;

// Stage
static lv_obj_t* skin_card;
static lv_obj_t* skin_image;
static lv_obj_t* skin_hint_label;
static lv_obj_t* preset_number_label;
static lv_obj_t* preset_name_label;
static lv_obj_t* amp_name_label;
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
static lv_obj_t* bpm_label;
static lv_obj_t* beat_dot;
static uint32_t beat_start_ms;
static uint8_t beat_lit;
static uint8_t beat_bpm;
static uint8_t slide_slot = 0xFF;
#endif
static lv_obj_t* bt_label;
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
// the Wi-Fi of the controller: an icon beside the Bluetooth one, a switch on the Pedal page
static lv_obj_t* wifi_label;
static lv_obj_t* wifi_toggle;
static lv_obj_t* wifi_toggle_state;
static uint8_t wifi_shown = 0xFF;
#endif
static lv_obj_t* bypass_badge;
static lv_obj_t* clip_badge;
static lv_obj_t* meter_panel;
static lv_obj_t* meter_fill[OPENRIG_UI_TONE_KNOB_COUNT];
static lv_obj_t* meter_value[OPENRIG_UI_TONE_KNOB_COUNT];
static uint8_t meter_shown[OPENRIG_UI_TONE_KNOB_COUNT];
static lv_obj_t* meter_name[OPENRIG_UI_TONE_KNOB_COUNT];
static lv_obj_t* meter_frame;
static uint8_t meter_context[OPENRIG_UI_TONE_KNOB_COUNT];
static lv_obj_t* edit_panel;
static lv_obj_t* edit_name;
static lv_obj_t* edit_value;
static lv_obj_t* edit_slider;
static uint8_t edit_knob = OPENRIG_UI_NOTHING_SHOWN;
static uint8_t edit_slot;
static uint8_t edit_shown;
static uint8_t edit_dragging;
static uint8_t edit_held;
static uint32_t edit_touch_ms;
static lv_coord_t edit_start_x;
static uint8_t edit_start_value;
static int8_t edit_step[2] = { -1, 1 };
static lv_obj_t* chain_panel;
static lv_obj_t* chain_chip[OPENRIG_BLOCK_COUNT];
static lv_obj_t* chain_icon[OPENRIG_BLOCK_COUNT];
static lv_obj_t* chain_label[OPENRIG_BLOCK_COUNT];
static OpenRigTile chain_tile[OPENRIG_BLOCK_COUNT];
static uint8_t chain_count;
#if !CONFIG_TONEX_CONTROLLER_IK_STAGE
static OpenRigSkin large_skin[OPENRIG_PRESET_COUNT];       // scaled once per preset, then only shown
#endif
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
static lv_obj_t* chain_image[OPENRIG_BLOCK_COUNT];
static lv_obj_t* chain_cab[OPENRIG_BLOCK_COUNT];
static OpenRigSkin chain_skin[OPENRIG_BLOCK_COUNT];
static lv_obj_t* block_image[OPENRIG_BLOCK_COUNT];
static lv_obj_t* block_cab[OPENRIG_BLOCK_COUNT];
static OpenRigSkin block_skin[OPENRIG_BLOCK_COUNT];
static lv_obj_t* editor_image;
static OpenRigSkin editor_skin;
static uint8_t chain_slot = 0xFF;   // the preset whose amp the tiles show
#endif

// Presets
static lv_obj_t* preset_card[OPENRIG_UI_PRESET_TILES];
static lv_obj_t* preset_number[OPENRIG_UI_PRESET_TILES];
static lv_obj_t* preset_image[OPENRIG_UI_PRESET_TILES];
static lv_obj_t* preset_tile_name[OPENRIG_UI_PRESET_TILES];
static lv_obj_t* preset_dot[OPENRIG_UI_PRESET_PAGES];
static lv_obj_t* preset_message_label;
#if !CONFIG_TONEX_CONTROLLER_IK_STAGE
static OpenRigSkin small_skin[OPENRIG_PRESET_COUNT];       // on Presets and on Tone
#endif
static uint8_t preset_tile_slot[OPENRIG_UI_PRESET_TILES];
static uint8_t preset_tile_active[OPENRIG_UI_PRESET_TILES];
static uint8_t preset_tile_skin[OPENRIG_UI_PRESET_TILES];
static char preset_tile_text[OPENRIG_UI_PRESET_TILES][OPENRIG_PRESET_NAME_LENGTH];
static uint8_t preset_page;
static uint8_t preset_pages;
static uint8_t preset_followed;

// Blocks and the settings of one block
static lv_obj_t* block_card[OPENRIG_BLOCK_COUNT];
static lv_obj_t* block_icon[OPENRIG_BLOCK_COUNT];
static lv_obj_t* block_category_label[OPENRIG_BLOCK_COUNT];
static lv_obj_t* block_model_label[OPENRIG_BLOCK_COUNT];
static OpenRigTile block_tile[OPENRIG_BLOCK_COUNT];
static lv_obj_t* block_loading_label;
static lv_obj_t* block_hint_label;
static lv_obj_t* block_editor_header;
static lv_obj_t* block_editor_icon;
static lv_obj_t* block_editor_title;
static lv_obj_t* block_editor_state;
static OpenRigBar block_editor_bar[OPENRIG_BLOCK_PARAMETER_COUNT];
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
// the models of a Mod, a Delay, a Reverb or a Cab, as a row of buttons above the bars
#define OPENRIG_UI_MODEL_BUTTONS    6
static lv_obj_t* model_button[OPENRIG_UI_MODEL_BUTTONS];
static lv_obj_t* model_caption[OPENRIG_UI_MODEL_BUTTONS];
static uint8_t model_context[OPENRIG_UI_MODEL_BUTTONS];
static uint8_t model_shown;                     // how many, 0 when the block has one model
static uint8_t model_shown_block = 255;
static uint8_t model_shown_category;
static uint8_t model_shown_model;
static uint8_t model_shown_on;
#endif
static OpenRigTile editor_tile;
static uint8_t editor_block;
static lv_point_t press_point;
static uint8_t press_held;

// Tone
static OpenRigBar tone_bar[OPENRIG_UI_TONE_KNOB_COUNT];
static lv_obj_t* tone_image;
static lv_obj_t* tone_number_label;
static lv_obj_t* tone_name_label;
static lv_obj_t* tone_bypass;
static lv_obj_t* tone_bypass_label;

// Looper
static lv_obj_t* looper_message_label;
static lv_obj_t* looper_memory_label;
static lv_obj_t* looper_card[OPENRIG_LOOP_COUNT];
static lv_obj_t* looper_title[OPENRIG_LOOP_COUNT];
static lv_obj_t* looper_state_label[OPENRIG_LOOP_COUNT];
static lv_obj_t* looper_time_label[OPENRIG_LOOP_COUNT];
static lv_obj_t* looper_tap[OPENRIG_LOOP_COUNT];
static lv_obj_t* looper_tap_label[OPENRIG_LOOP_COUNT];
static OpenRigBar looper_bar[OPENRIG_LOOP_COUNT];
static lv_obj_t* looper_stop_all;
static uint8_t looper_context[OPENRIG_LOOP_COUNT];

// Pedal
static OpenRigBar global_bar[OPENRIG_UI_GLOBAL_SLIDER_COUNT];
static lv_obj_t* global_toggle[OPENRIG_UI_GLOBAL_TOGGLE_COUNT];
static lv_obj_t* global_toggle_state[OPENRIG_UI_GLOBAL_TOGGLE_COUNT];
static uint8_t global_toggle_context[OPENRIG_UI_GLOBAL_TOGGLE_COUNT];
#if !CONFIG_TONEX_CONTROLLER_IK_STAGE
static lv_obj_t* choice_value_label[OPENRIG_UI_CHOICE_COUNT];
static uint8_t choice_context[OPENRIG_UI_CHOICE_COUNT][2];
#endif
static lv_obj_t* status_label;

// What the buttons do: the list of buttons, and over it the list of actions
static lv_obj_t* buttons_panel;
static lv_obj_t* button_card[OPENRIG_BUTTON_COUNT];
static lv_obj_t* button_caption[OPENRIG_BUTTON_COUNT];
static lv_obj_t* button_text[OPENRIG_BUTTON_COUNT];
static uint8_t button_context[OPENRIG_BUTTON_COUNT];
static lv_obj_t* swap_button;
static lv_obj_t* swap_label;
static lv_obj_t* hold_label;
static lv_obj_t* actions_panel;
static lv_obj_t* actions_title;
static lv_obj_t* action_card[OPENRIG_UI_ACTION_TILES];
static lv_obj_t* action_label[OPENRIG_UI_ACTION_TILES];
static uint8_t action_value[OPENRIG_UI_ACTION_TILES];
static lv_obj_t* action_tab[OPENRIG_UI_ACTION_PAGES];
static uint8_t action_button;
static uint8_t button_marked = OPENRIG_UI_NOTHING_SHOWN;
static uint8_t button_count_seen;

// Picture picker
static lv_obj_t* picker_title;
static lv_obj_t* picker_page_label;
static lv_obj_t* picker_card[OPENRIG_UI_PICKER_CARDS];
static lv_obj_t* picker_image[OPENRIG_UI_PICKER_CARDS];
static OpenRigSkin picker_skin[OPENRIG_UI_PICKER_CARDS];
static uint8_t picker_slot;
static uint8_t picker_page;
static uint8_t swiped;

// Navigation and the screen lock
static lv_obj_t* nav_button[OPENRIG_UI_VIEW_COUNT];
static lv_obj_t* nav_label[OPENRIG_UI_VIEW_COUNT];
static lv_obj_t* nav_line[OPENRIG_UI_VIEW_COUNT];
static enum OpenRigView view_context[OPENRIG_UI_VIEW_COUNT];
static lv_obj_t* lock_shield;
static lv_obj_t* lock_button;
static lv_obj_t* lock_shackle;
static lv_obj_t* lock_body;
static lv_obj_t* lock_text;
static uint32_t lock_press_ms;
static uint8_t lock_handled;
static uint8_t locked;

// Tuner
static lv_obj_t* tuner_tick[OPENRIG_UI_TUNER_TICKS];
static lv_point_t tuner_tick_points[OPENRIG_UI_TUNER_TICKS][2];
static lv_obj_t* tuner_needle;
static lv_point_t tuner_needle_points[2];
static lv_obj_t* tuner_note_label;
static lv_obj_t* tuner_sharp_label;
static lv_obj_t* tuner_octave_label;
static lv_obj_t* tuner_cents_label;
static lv_obj_t* tuner_flat_arrow;
static lv_obj_t* tuner_sharp_arrow;
static int16_t tuner_shown_x16;
static uint32_t tuner_shown_color;
static uint8_t tuner_shown_note;

// Choice of the language
static lv_obj_t* language_panel;
static lv_obj_t* language_card[OPENRIG_LANG_COUNT];
static uint8_t language_context[OPENRIG_LANG_COUNT];
static uint8_t language_shown;

// Labels with a fixed text, which changes with the language only
typedef struct
{
    lv_obj_t* label;
    uint8_t text;
    const char* before;
    const char* after;
} OpenRigBoundLabel;

static OpenRigBoundLabel bound_label[OPENRIG_UI_BOUND_LABELS];
static uint8_t bound_count;

static uint32_t last_refresh_ms;
static uint8_t initialized;
static uint8_t current_view;
static uint8_t blocks_request_sent;
static uint8_t parameters_request_sent;
static uint8_t meters_request_sent;
static uint8_t looper_view_sent = 0xFF;
static uint8_t bt_connected;

static OpenRigStatus shown;
static uint8_t shown_valid;

static uint32_t openrig_ui_now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000U);
}

static lv_obj_t* openrig_ui_label(lv_obj_t* parent, const lv_font_t* font, uint32_t color,
                                  lv_coord_t x, lv_coord_t y, lv_coord_t width, lv_text_align_t align)
{
    lv_obj_t* label = lv_label_create(parent);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_width(label, width);
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_text_align(label, align, LV_PART_MAIN);
    lv_label_set_text(label, "");
    return label;
}

static void openrig_ui_show_bound(const OpenRigBoundLabel* bound)
{
    char text[96];

    snprintf(text, sizeof(text), "%s%s%s", bound->before, openrig_tr(bound->text), bound->after);
    lv_label_set_text(bound->label, text);
}

// Gives a label a text of openrig_lang.h, between two others that stay ("" for none)
static void openrig_ui_bind_between(lv_obj_t* label, uint8_t text, const char* before, const char* after)
{
    if (bound_count >= OPENRIG_UI_BOUND_LABELS)
        return;
    bound_label[bound_count] = (OpenRigBoundLabel){ label, text, before, after };
    openrig_ui_show_bound(&bound_label[bound_count]);
    bound_count++;
}

static void openrig_ui_bind(lv_obj_t* label, uint8_t text)
{
    openrig_ui_bind_between(label, text, "", "");
}

// The caption of a button
static void openrig_ui_bind_button(lv_obj_t* button, uint8_t text)
{
    openrig_ui_bind(lv_obj_get_child(button, 0), text);
}

static void openrig_ui_set_text_if_changed(lv_obj_t* label, const char* text)
{
    if (strcmp(lv_label_get_text(label), text) != 0)
        lv_label_set_text(label, text);
}

static lv_obj_t* openrig_ui_box(lv_obj_t* parent, lv_coord_t x, lv_coord_t y, lv_coord_t width,
                                lv_coord_t height, uint32_t color, lv_coord_t radius)
{
    lv_obj_t* box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, width, height);
    lv_obj_set_style_bg_color(box, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(box, radius, LV_PART_MAIN);
    lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return box;
}

// Setting a style redraws the object even when nothing changed
static void openrig_ui_set_text_color(lv_obj_t* obj, uint32_t color)
{
    if (lv_color_to32(lv_obj_get_style_text_color(obj, LV_PART_MAIN)) != lv_color_to32(lv_color_hex(color)))
        lv_obj_set_style_text_color(obj, lv_color_hex(color), LV_PART_MAIN);
}

static void openrig_ui_set_bg_color(lv_obj_t* obj, uint32_t color)
{
    if (lv_color_to32(lv_obj_get_style_bg_color(obj, LV_PART_MAIN)) != lv_color_to32(lv_color_hex(color)))
        lv_obj_set_style_bg_color(obj, lv_color_hex(color), LV_PART_MAIN);
}

// A tile and its texts: orange with black text when it is active
static void openrig_ui_set_card_style(lv_obj_t* card, uint8_t active, uint8_t empty)
{
    openrig_ui_set_bg_color(card, active ? OPENRIG_UI_COLOR_ACCENT :
                                  (empty ? OPENRIG_UI_COLOR_EMPTY : OPENRIG_UI_COLOR_PANEL));
    for (uint32_t index = 0; index < lv_obj_get_child_cnt(card); index++)
    {
        lv_obj_t* child = lv_obj_get_child(card, (int32_t)index);

        if (lv_obj_check_type(child, &lv_label_class))
            openrig_ui_set_text_color(child, active ? OPENRIG_UI_COLOR_BG :
                                             (empty ? OPENRIG_UI_COLOR_ICON_OFF : OPENRIG_UI_COLOR_TEXT));
    }
}

// The first font in which the text fits without breaking a word; the last one when none does.
// The line space of the label is set to match.
static const lv_font_t* openrig_ui_fit_text(lv_obj_t* label, const char* text, lv_coord_t width,
                                            lv_coord_t height, const lv_font_t* const* fonts, uint8_t count,
                                            lv_coord_t* text_height)
{
    const lv_font_t* font = fonts[0];
    lv_point_t size = { 0, 0 };
    lv_coord_t space = 0;

    for (uint8_t index = 0; index < count; index++)
    {
        const char* word = text;
        uint8_t fits = 1;

        font = fonts[index];
        space = -(lv_font_get_line_height(font) / 7);
        while (*word != 0)
        {
            size_t length = strcspn(word, " ");

            if (lv_txt_get_width(word, length, font, 0, LV_TEXT_FLAG_NONE) > width)
                fits = 0;
            word += length;
            word += strspn(word, " ");
        }
        lv_txt_get_size(&size, text, font, 0, space, width, LV_TEXT_FLAG_NONE);
        if (fits && (size.y <= height))
            break;
    }
    if (text_height != NULL)
        *text_height = (size.y < height) ? size.y : height;
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_line_space(label, space, LV_PART_MAIN);
    return font;
}

static void openrig_ui_refresh_tuner(const OpenRigStatus* status);
static void openrig_ui_show_view(enum OpenRigView view);
static void openrig_ui_tuner_tapped(lv_event_t* event);
static void openrig_ui_open_picker(uint8_t slot);
static void openrig_ui_raise_lock(void);
static void openrig_ui_edit_close(void);

static const OpenRigCategoryStyle* openrig_ui_category(uint8_t category)
{
    for (size_t index = 0; index < (sizeof(category_style) / sizeof(category_style[0])); index++)
    {
        if (category_style[index].category == category)
            return &category_style[index];
    }
    return &unknown_category_style;
}

static lv_obj_t* openrig_ui_icon(lv_obj_t* parent, const lv_img_dsc_t* image, lv_coord_t x, lv_coord_t y)
{
    lv_obj_t* icon = lv_img_create(parent);
    lv_img_set_src(icon, image);
    lv_obj_set_pos(icon, x, y);
    lv_obj_set_style_img_recolor_opa(icon, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_img_recolor(icon, lv_color_hex(OPENRIG_UI_COLOR_ICON_OFF), LV_PART_MAIN);
    lv_obj_clear_flag(icon, LV_OBJ_FLAG_CLICKABLE);
    return icon;
}

// On: the colour of its category with black on it. Off: dark.
static void openrig_ui_style_block(lv_obj_t* card, lv_obj_t* icon, const OpenRigCategoryStyle* style, uint8_t on)
{
    openrig_ui_set_bg_color(card, on ? style->color : OPENRIG_UI_COLOR_PANEL);
    lv_obj_set_style_img_recolor(icon, lv_color_hex(on ? OPENRIG_UI_COLOR_BG : OPENRIG_UI_COLOR_ICON_OFF),
                                 LV_PART_MAIN);
    for (uint32_t index = 0; index < lv_obj_get_child_cnt(card); index++)
    {
        lv_obj_t* child = lv_obj_get_child(card, (int32_t)index);

        if (lv_obj_check_type(child, &lv_label_class))
            openrig_ui_set_text_color(child, on ? OPENRIG_UI_COLOR_BG : OPENRIG_UI_COLOR_TEXT_OFF);
    }
}

// Wraps text onto at most two lines of a fixed two-line label and centres a single line
// vertically. Padding is set before the text because LVGL places "..." using the content
// height at the moment the text is set.
static void openrig_ui_set_wrapped_text(lv_obj_t* label, const lv_font_t* font, lv_coord_t width,
                                        const char* text)
{
    lv_coord_t line_height = lv_font_get_line_height(font);
    lv_point_t size;

    if (strcmp(lv_label_get_text(label), text) == 0)
        return;
    lv_txt_get_size(&size, text, font, 0, 0, width, LV_TEXT_FLAG_NONE);
    lv_obj_set_style_pad_top(label, (size.y <= line_height) ? (line_height / 2) : 0, LV_PART_MAIN);
    lv_label_set_text(label, text);
}

static lv_obj_t* openrig_ui_wrapped_label(lv_obj_t* parent, const lv_font_t* font, uint32_t color,
                                          lv_coord_t x, lv_coord_t y, lv_coord_t width,
                                          lv_text_align_t align)
{
    lv_obj_t* label = openrig_ui_label(parent, font, color, x, y, width, align);
    lv_obj_set_height(label, 2 * lv_font_get_line_height(font));
    return label;
}

static void openrig_ui_set_hidden(lv_obj_t* obj, uint8_t hidden)
{
    if (hidden && !lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN))
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    else if (!hidden && lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN))
        lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

static void openrig_ui_show_view(enum OpenRigView view)
{
    // where the clipping warning covers the least
    static const lv_point_t badge_place[OPENRIG_UI_VIEW_COUNT] =
    {
        { 634, 206 }, { 634, 384 }, { 634, 384 }, { 470, 18 }, { 634, 384 }, { 634, 380 }
    };
    lv_obj_t* panels[OPENRIG_UI_VIEW_COUNT] =
    {
        stage_panel, preset_panel, blocks_panel, tone_panel, looper_panel, global_panel
    };

    if (view >= OPENRIG_UI_VIEW_COUNT)
        return;
    // the settings of a block lie over the view; choosing a view closes them
    openrig_ui_set_hidden(block_editor_panel, 1);
    openrig_ui_edit_close();
    if (current_view == view)
        return;

    current_view = view;
    for (uint8_t index = 0; index < OPENRIG_UI_VIEW_COUNT; index++)
    {
        uint8_t active = index == (uint8_t)view;

        openrig_ui_set_hidden(panels[index], !active);
        openrig_ui_set_hidden(nav_line[index], !active);
        lv_obj_set_style_text_font(nav_label[index], active ? &openrig_bold_18 : &openrig_medium_16, LV_PART_MAIN);
        lv_obj_set_y(nav_label[index], active ? 14 : 16);
        openrig_ui_set_text_color(nav_label[index], active ? OPENRIG_UI_COLOR_ACCENT : OPENRIG_UI_COLOR_MUTED);
    }
    lv_obj_set_pos(clip_badge, badge_place[view].x, badge_place[view].y);

    if (view == OPENRIG_VIEW_BLOCKS)
        blocks_request_sent = 0;
    else if ((view == OPENRIG_VIEW_GLOBAL) || (view == OPENRIG_VIEW_TONE))
        parameters_request_sent = 0;
    else if (view == OPENRIG_VIEW_PRESETS)
        preset_followed = OPENRIG_UI_NOTHING_SHOWN;
}

static void openrig_ui_nav_event(lv_event_t* event)
{
    enum OpenRigView* view = lv_event_get_user_data(event);
    openrig_ui_show_view(*view);
}

static void openrig_ui_preset_event(lv_event_t* event)
{
    const uint8_t* slot = lv_event_get_user_data(event);

    if (shown_valid && shown.presets_known && (*slot < OPENRIG_PRESET_COUNT) && (shown.preset[*slot].flags & 1U))
        openrig_usb_select_preset(*slot);
}

// Tiles on Stage and on Blocks: a tap switches the effect, a hold opens its settings
static void openrig_ui_block_event(lv_event_t* event)
{
    const OpenRigTile* tile = lv_event_get_user_data(event);
    lv_event_code_t code = lv_event_get_code(event);
    lv_point_t point;
    uint8_t moved;

    lv_indev_get_point(lv_indev_get_act(), &point);
    if (code == LV_EVENT_PRESSED)
    {
        press_point = point;
        press_held = 0;
        return;
    }

    moved = (abs(point.x - press_point.x) > OPENRIG_UI_TAP_RANGE) ||
            (abs(point.y - press_point.y) > OPENRIG_UI_TAP_RANGE);
    // the tiles stay while a new preset loads, but they are of the old one
    if (moved || !shown_valid || !shown.blocks_known || (tile->id >= OPENRIG_BLOCK_COUNT))
        return;

    if (code == LV_EVENT_LONG_PRESSED)
    {
        press_held = 1;
        editor_block = tile->id;
        editor_tile.id = OPENRIG_UI_NOTHING_SHOWN;
        openrig_ui_set_hidden(block_editor_panel, 0);
    }
    else if ((code == LV_EVENT_CLICKED) && !press_held)
    {
        openrig_usb_toggle_block_enabled(tile->id);
    }
}

static void openrig_ui_add_block_events(lv_obj_t* card, OpenRigTile* tile)
{
    lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(card, openrig_ui_block_event, LV_EVENT_PRESSED, tile);
    lv_obj_add_event_cb(card, openrig_ui_block_event, LV_EVENT_LONG_PRESSED, tile);
    lv_obj_add_event_cb(card, openrig_ui_block_event, LV_EVENT_CLICKED, tile);
}

static unsigned openrig_ui_percent(uint8_t value)
{
    return ((unsigned)value * 100U) / 127U;
}

static void openrig_ui_format_global(char* text, size_t size, const char** unit, uint8_t index,
                                     uint8_t value)
{
    int tenths;

    switch (global_slider_def[index].format)
    {
        case OPENRIG_FORMAT_INPUT_TRIM:
            // OpenRig maps 0..64..127 to -15..0..+15 dB.
            tenths = (value <= 64) ? (((int)value - 64) * 150) / 64 : (((int)value - 64) * 150) / 63;
            snprintf(text, size, "%c%d.%d", tenths < 0 ? '-' : '+', abs(tenths) / 10, abs(tenths) % 10);
            *unit = "dB";
            break;

        case OPENRIG_FORMAT_LIMITER_CEILING:
            // 0..127 maps to -12.7..0.0 dBFS in 0.1 dB steps.
            tenths = 127 - (int)value;
            snprintf(text, size, "%s%d.%d", tenths ? "-" : "", tenths / 10, tenths % 10);
            *unit = "dB";
            break;

        case OPENRIG_FORMAT_MASTER:
            // -40 to +3 dB
            tenths = -400 + ((((int)value * 430) + 63) / 127);
            snprintf(text, size, "%s%d.%d", (tenths < 0) ? "-" : "+", abs(tenths) / 10, abs(tenths) % 10);
            *unit = "dB";
            break;

        case OPENRIG_FORMAT_BPM:
            snprintf(text, size, "%d", 40 + ((((int)value * 200) + 63) / 127));
            *unit = "";
            break;

        default:
            snprintf(text, size, "%u", openrig_ui_percent(value));
            *unit = "";
            break;
    }
}

// The filled part is painted on the box, not an object of its own: LVGL would redraw all of an
// object that changes its size, and a drag has to be smooth.
static void openrig_ui_draw_bar(lv_event_t* event)
{
    const OpenRigBar* bar = lv_event_get_user_data(event);
    lv_draw_rect_dsc_t style;
    lv_area_t area;

    if (bar->filled <= 0)
        return;
    lv_draw_rect_dsc_init(&style);
    style.bg_color = lv_color_hex(bar->color);
    lv_obj_get_coords(bar->box, &area);
    area.y1 = area.y2 + 1 - bar->filled;
    lv_draw_rect(lv_event_get_draw_ctx(event), &style, &area);
}

static void openrig_ui_show_bar(OpenRigBar* bar, uint8_t known, uint8_t value)
{
    lv_coord_t height = lv_obj_get_style_height(bar->box, LV_PART_MAIN);
    lv_coord_t filled = known ? (lv_coord_t)((height * value) / 127) : 0;
    // the digits are black once the fill covers them
    lv_coord_t value_top = height - lv_obj_get_style_y(bar->value, LV_PART_MAIN) -
                           (lv_font_get_line_height(lv_obj_get_style_text_font(bar->value, LV_PART_MAIN)) / 4);
    uint8_t dark = bar->color == OPENRIG_UI_COLOR_VOLUME;
    const char* unit = "";
    char text[24];
    char number[16];

    bar->known = known;
    bar->shown = value;
    if (filled != bar->filled)
    {
        lv_area_t area;

        lv_obj_get_coords(bar->box, &area);
        area.y1 = area.y2 + 1 - LV_MAX(filled, bar->filled);
        area.y2 = area.y2 - LV_MIN(filled, bar->filled);
        bar->filled = filled;
        lv_obj_invalidate_area(bar->box, &area);
    }
    openrig_ui_set_text_color(bar->value, (!dark && (filled >= value_top)) ? OPENRIG_UI_COLOR_BG :
                                                                             OPENRIG_UI_COLOR_TEXT);
    openrig_ui_set_text_color(bar->name, (!dark && (filled >= (height - 24))) ? OPENRIG_UI_COLOR_BG :
                                                                                OPENRIG_UI_COLOR_TEXT);

    if (!known)
        snprintf(text, sizeof(text), "-");
    else if (bar->kind == OPENRIG_SLIDER_GLOBAL)
    {
        openrig_ui_format_global(number, sizeof(number), &unit, bar->id, value);
        snprintf(text, sizeof(text), "%s%s%s", number, unit[0] ? " " : "", unit);
    }
    else
        snprintf(text, sizeof(text), "%u", openrig_ui_percent(value));
    openrig_ui_set_text_if_changed(bar->value, text);
}

// Leaves the bar alone while it is dragged, so that the pedal cannot fight the finger
static void openrig_ui_refresh_bar(OpenRigBar* bar, uint8_t known, uint8_t value)
{
    if (!bar->dragging && ((bar->known != known) || (known && (bar->shown != value))))
        openrig_ui_show_bar(bar, known, value);
}

static void openrig_ui_bar_event(lv_event_t* event)
{
    OpenRigBar* bar = lv_event_get_user_data(event);
    lv_event_code_t code = lv_event_get_code(event);
    lv_point_t point;
    int value;

    if ((code == LV_EVENT_RELEASED) || (code == LV_EVENT_PRESS_LOST))
    {
        bar->dragging = 0;
        return;
    }

    lv_indev_get_point(lv_indev_get_act(), &point);
    if (code == LV_EVENT_PRESSED)
    {
        bar->start_y = point.y;
        bar->dragging = 0;
        return;
    }
    if (!bar->known)
        return;
    if (!bar->dragging)
    {
        if (abs(point.y - bar->start_y) < OPENRIG_UI_DRAG_START)
            return;
        bar->dragging = 1;
        bar->start_y = point.y;
        bar->start_value = bar->shown;
    }

    value = bar->start_value + (((bar->start_y - point.y) * 127) / lv_obj_get_style_height(bar->box, LV_PART_MAIN));
    value = (value < 0) ? 0 : ((value > 127) ? 127 : value);
    if (value == bar->shown)
        return;
    openrig_ui_show_bar(bar, 1, (uint8_t)value);

    if (bar->kind == OPENRIG_SLIDER_GLOBAL)
        openrig_usb_set_parameter(global_slider_def[bar->id].parameter, (uint8_t)value);
    else if (bar->kind == OPENRIG_SLIDER_TONE)
        openrig_usb_set_parameter(tone_knob_def[bar->id].parameter, (uint8_t)value);
    else if (bar->kind == OPENRIG_SLIDER_LOOP)
        openrig_usb_looper(OPENRIG_LOOPER_LEVEL, bar->id, (uint8_t)value);
    else
        openrig_usb_set_block_parameter(editor_block, bar->id, (uint8_t)value);
}

static void openrig_ui_create_bar(OpenRigBar* bar, lv_obj_t* parent, lv_coord_t x, lv_coord_t y, lv_coord_t width,
                                  lv_coord_t height, const lv_font_t* name_font, const lv_font_t* value_font,
                                  uint32_t color, uint8_t kind, uint8_t id)
{
    lv_coord_t value_height = lv_font_get_line_height(value_font);

    bar->kind = kind;
    bar->id = id;
    bar->color = color;
    bar->box = openrig_ui_box(parent, x, y, width, height, OPENRIG_UI_COLOR_PANEL, 0);
    lv_obj_add_event_cb(bar->box, openrig_ui_draw_bar, LV_EVENT_DRAW_MAIN_END, bar);
    bar->name = openrig_ui_label(bar->box, name_font, OPENRIG_UI_COLOR_TEXT, 2, 8, width - 4, LV_TEXT_ALIGN_CENTER);
    lv_label_set_long_mode(bar->name, LV_LABEL_LONG_WRAP);
    bar->value = openrig_ui_label(bar->box, value_font, OPENRIG_UI_COLOR_TEXT, 0, height - value_height - 4, width,
                                  LV_TEXT_ALIGN_CENTER);
    lv_obj_add_flag(bar->box, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(bar->box, openrig_ui_bar_event, LV_EVENT_PRESSED, bar);
    lv_obj_add_event_cb(bar->box, openrig_ui_bar_event, LV_EVENT_PRESSING, bar);
    lv_obj_add_event_cb(bar->box, openrig_ui_bar_event, LV_EVENT_RELEASED, bar);
    lv_obj_add_event_cb(bar->box, openrig_ui_bar_event, LV_EVENT_PRESS_LOST, bar);
    openrig_ui_show_bar(bar, 0, 0);
}

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
// On or off at once, without a restart
static void openrig_ui_wifi_event(lv_event_t* event)
{
    (void)event;
    wifi_config_set_enabled(wifi_config_state() == WIFI_STATE_OFF);
}

// Grey: off. White: on, no phone yet. Green: a phone is connected.
static void openrig_ui_refresh_wifi(void)
{
    uint8_t state = wifi_config_state();

    if (state == wifi_shown)
        return;
    wifi_shown = state;
    lv_obj_set_style_text_color(wifi_label, lv_color_hex((state == WIFI_STATE_CONNECTED) ? OPENRIG_UI_COLOR_WIFI_ON :
                                                         (state == WIFI_STATE_ON) ? OPENRIG_UI_COLOR_WIFI_WAIT :
                                                         OPENRIG_UI_COLOR_ICON_OFF), LV_PART_MAIN);
    lv_label_set_text(wifi_toggle_state, openrig_tr((state == WIFI_STATE_OFF) ? TR_OFF : TR_ON));
    openrig_ui_set_card_style(wifi_toggle, state != WIFI_STATE_OFF, 0);
}
#endif

static void openrig_ui_toggle_event(lv_event_t* event)
{
    uint8_t* index = lv_event_get_user_data(event);
    uint8_t parameter = global_toggle_def[*index].parameter;

    if (!shown_valid || !shown.parameters_known || !shown.parameter_valid[parameter])
        return;

    openrig_usb_set_parameter(parameter, shown.parameters[parameter] >= 64 ? 0 : 127);
}

static void openrig_ui_editor_back_event(lv_event_t* event)
{
    (void)event;
    openrig_ui_set_hidden(block_editor_panel, 1);
}

static void openrig_ui_editor_state_event(lv_event_t* event)
{
    (void)event;
    openrig_usb_toggle_block_enabled(editor_block);
}

// Places a line from one radius to another at an angle of the dial, in an object no larger than the
// line: what moves 25 times a second must not redraw the screen. Cents are in sixteenths.
static void openrig_ui_place_tuner_line(lv_obj_t* line, lv_point_t* points, int32_t cents_x16, lv_coord_t inner,
                                        lv_coord_t outer)
{
    // One degree of sweep per cent; lv_trigo uses whole degrees, so interpolate for smoothness.
    int32_t tenths = (cents_x16 * OPENRIG_UI_TUNER_SWEEP * 10) / (2 * OPENRIG_UI_CENTS_RANGE * 16);
    int16_t angle = (int16_t)(tenths / 10);
    int32_t frac = tenths % 10;
    int32_t sine;
    int32_t cosine;
    lv_point_t from;
    lv_point_t to;
    lv_coord_t left;

    if (frac < 0)
    {
        angle--;
        frac += 10;
    }
    sine = (lv_trigo_sin(angle) * (10 - frac) + lv_trigo_sin(angle + 1) * frac) / 10;
    cosine = (lv_trigo_cos(angle) * (10 - frac) + lv_trigo_cos(angle + 1) * frac) / 10;
    from.x = (lv_coord_t)((inner * sine) / 32767);
    from.y = (lv_coord_t)(-(inner * cosine) / 32767);
    to.x = (lv_coord_t)((outer * sine) / 32767);
    to.y = (lv_coord_t)(-(outer * cosine) / 32767);
    left = LV_MIN(from.x, to.x);
    points[0].x = from.x - left;
    points[0].y = from.y - to.y;
    points[1].x = to.x - left;
    points[1].y = 0;
    lv_obj_set_pos(line, OPENRIG_UI_TUNER_CX + left, OPENRIG_UI_TUNER_CY + to.y);
    lv_line_set_points(line, points, 2);
}

static uint8_t openrig_ui_major_tick(uint8_t tick)
{
    return (tick % 10) == 0;
}

// Lights the ticks between the middle and the pitch. No cents: none.
static void openrig_ui_light_ticks(uint8_t lit, int cents, uint32_t color)
{
    for (uint8_t tick = 0; tick < OPENRIG_UI_TUNER_TICKS; tick++)
    {
        int at = (tick - (OPENRIG_UI_TUNER_TICKS / 2)) * 5;      // in half cents
        uint8_t on = lit && (at >= LV_MIN(cents * 2, 0)) && (at <= LV_MAX(cents * 2, 0));
        lv_color_t wanted = lv_color_hex(on ? color : (openrig_ui_major_tick(tick) ? OPENRIG_UI_COLOR_TEXT_OFF :
                                                                                     OPENRIG_UI_COLOR_ICON_OFF));

        if (lv_color_to32(lv_obj_get_style_line_color(tuner_tick[tick], LV_PART_MAIN)) != lv_color_to32(wanted))
            lv_obj_set_style_line_color(tuner_tick[tick], wanted, LV_PART_MAIN);
    }
}

static void openrig_ui_create_tuner(lv_obj_t* screen)
{
    lv_obj_t* label;
    lv_coord_t label_y;

    tuner_panel = openrig_ui_box(screen, 0, 0, 800, 480, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(tuner_panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(tuner_panel, openrig_ui_tuner_tapped, LV_EVENT_CLICKED, NULL);

    label = openrig_ui_label(tuner_panel, &openrig_bold_28, OPENRIG_UI_COLOR_ACCENT, 0, 16, 800,
                             LV_TEXT_ALIGN_CENTER);
    openrig_ui_bind(label, TR_TUNER);

    // A -50..+50 cent arc of ticks around a pivot below the note. Ticks between centre and the
    // current pitch light up; the needle rides over the scale.
    openrig_ui_box(tuner_panel, OPENRIG_UI_TUNER_CX - 20, OPENRIG_UI_TUNER_CY - OPENRIG_UI_TUNER_RADIUS - 26, 40, 8,
                   OPENRIG_UI_COLOR_IN_TUNE, 0);
    for (uint8_t tick = 0; tick < OPENRIG_UI_TUNER_TICKS; tick++)
    {
        uint8_t major = openrig_ui_major_tick(tick);

        tuner_tick[tick] = lv_line_create(tuner_panel);
        lv_obj_set_style_line_width(tuner_tick[tick], major ? 8 : 5, LV_PART_MAIN);
        lv_obj_clear_flag(tuner_tick[tick], LV_OBJ_FLAG_CLICKABLE);
        openrig_ui_place_tuner_line(tuner_tick[tick], tuner_tick_points[tick],
                                    (tick - (OPENRIG_UI_TUNER_TICKS / 2)) * 40,
                                    OPENRIG_UI_TUNER_RADIUS - (major ? 40 : 22), OPENRIG_UI_TUNER_RADIUS);
    }

    label_y = OPENRIG_UI_TUNER_CY - 168;
    label = openrig_ui_label(tuner_panel, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 116, label_y, 120,
                             LV_TEXT_ALIGN_LEFT);
    lv_label_set_text(label, "-50");
    label = openrig_ui_label(tuner_panel, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 564, label_y, 120,
                             LV_TEXT_ALIGN_RIGHT);
    lv_label_set_text(label, "+50");
    label = openrig_ui_label(tuner_panel, &openrig_medium_16, OPENRIG_UI_COLOR_MUTED, 116, label_y + 26, 120,
                             LV_TEXT_ALIGN_LEFT);
    openrig_ui_bind(label, TR_FLAT);
    label = openrig_ui_label(tuner_panel, &openrig_medium_16, OPENRIG_UI_COLOR_MUTED, 564, label_y + 26, 120,
                             LV_TEXT_ALIGN_RIGHT);
    openrig_ui_bind(label, TR_SHARP);

    tuner_needle = lv_line_create(tuner_panel);
    lv_obj_set_style_line_width(tuner_needle, 8, LV_PART_MAIN);
    lv_obj_set_style_line_rounded(tuner_needle, true, LV_PART_MAIN);
    lv_obj_set_style_line_color(tuner_needle, lv_color_hex(OPENRIG_UI_COLOR_TEXT), LV_PART_MAIN);
    lv_obj_clear_flag(tuner_needle, LV_OBJ_FLAG_CLICKABLE);

    tuner_note_label = lv_label_create(tuner_panel);
    lv_obj_set_style_text_font(tuner_note_label, &openrig_font_note, LV_PART_MAIN);
    lv_obj_set_style_text_color(tuner_note_label, lv_color_hex(OPENRIG_UI_COLOR_TEXT), LV_PART_MAIN);
    tuner_sharp_label = lv_label_create(tuner_panel);
    lv_obj_set_style_text_font(tuner_sharp_label, &lv_font_montserrat_48, LV_PART_MAIN);
    tuner_octave_label = lv_label_create(tuner_panel);
    lv_obj_set_style_text_font(tuner_octave_label, &lv_font_montserrat_30, LV_PART_MAIN);
    lv_obj_set_style_text_color(tuner_octave_label, lv_color_hex(OPENRIG_UI_COLOR_MUTED), LV_PART_MAIN);

    tuner_cents_label = openrig_ui_label(tuner_panel, &openrig_bold_36, OPENRIG_UI_COLOR_MUTED,
                                         250, 330, 300, LV_TEXT_ALIGN_CENTER);
    // Arrows point the way to tune: right (up) when flat, left (down) when sharp.
    tuner_flat_arrow = openrig_ui_label(tuner_panel, &lv_font_montserrat_48, OPENRIG_UI_COLOR_LINE,
                                        150, 318, 110, LV_TEXT_ALIGN_RIGHT);
    lv_label_set_text(tuner_flat_arrow, LV_SYMBOL_RIGHT LV_SYMBOL_RIGHT);
    tuner_sharp_arrow = openrig_ui_label(tuner_panel, &lv_font_montserrat_48, OPENRIG_UI_COLOR_LINE,
                                         540, 318, 110, LV_TEXT_ALIGN_LEFT);
    lv_label_set_text(tuner_sharp_arrow, LV_SYMBOL_LEFT LV_SYMBOL_LEFT);

    label = openrig_ui_label(tuner_panel, &openrig_bold_18, OPENRIG_UI_COLOR_MUTED, 0, 436, 720,
                             LV_TEXT_ALIGN_CENTER);
    openrig_ui_bind(label, TR_TUNER_EXIT);

    tuner_shown_note = 0xFF;
    lv_obj_add_flag(tuner_panel, LV_OBJ_FLAG_HIDDEN);
}

static void openrig_ui_tuner_tapped(lv_event_t* event)
{
    (void)event;
    openrig_usb_set_tuner(0);
}

// A flat button with a centred label
static lv_obj_t* openrig_ui_button(lv_obj_t* parent, lv_coord_t x, lv_coord_t y, lv_coord_t width,
                                   lv_coord_t height, const lv_font_t* font, const char* text,
                                   lv_event_cb_t callback, void* context, lv_obj_t** label)
{
    lv_obj_t* button = openrig_ui_box(parent, x, y, width, height, OPENRIG_UI_COLOR_PANEL, 0);
    lv_obj_t* caption = openrig_ui_label(button, font, OPENRIG_UI_COLOR_TEXT, 0,
                                         (height - lv_font_get_line_height(font)) / 2, width,
                                         LV_TEXT_ALIGN_CENTER);

    lv_label_set_text(caption, text);
    // a filter, because the colour itself changes with the state
    lv_obj_set_style_opa(button, LV_OPA_70, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_add_flag(button, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(button, callback, LV_EVENT_CLICKED, context);
    if (label != NULL)
        *label = caption;
    return button;
}

static void openrig_ui_stage_gesture(lv_event_t* event)
{
    lv_dir_t direction = lv_indev_get_gesture_dir(lv_indev_get_act());

    (void)event;
    // like turning pages: swipe left for the next preset
    if (direction == LV_DIR_LEFT)
        openrig_usb_step_preset(1);
    else if (direction == LV_DIR_RIGHT)
        openrig_usb_step_preset(-1);
    else
        return;

    swiped = 1;
    lv_indev_wait_release(lv_indev_get_act());
}

static void openrig_ui_skin_event(lv_event_t* event)
{
    // a finger that swipes slowly must not open the picker
    if (lv_event_get_code(event) == LV_EVENT_PRESSED)
        swiped = 0;
    else if (!swiped && shown_valid && shown.presets_known && (openrig_skins_count() > 0) &&
             (shown.preset[shown.active_slot].flags & 1U))
        openrig_ui_open_picker(shown.active_slot);
}

static lv_obj_t* openrig_ui_badge(lv_obj_t* parent, lv_coord_t x, lv_coord_t y, lv_coord_t width, const char* text)
{
    lv_obj_t* badge = openrig_ui_box(parent, x, y, width, 36, OPENRIG_UI_COLOR_ERR, 0);
    lv_obj_t* label = openrig_ui_label(badge, &openrig_bold_22, OPENRIG_UI_COLOR_TEXT, 0, 5, width, LV_TEXT_ALIGN_CENTER);

    lv_label_set_text(label, text);
    lv_obj_add_flag(badge, LV_OBJ_FLAG_HIDDEN);
    return badge;
}

// Painted like the bars, so that a drag redraws only what changes
static void openrig_ui_edit_draw(lv_event_t* event)
{
    lv_draw_rect_dsc_t style;
    lv_area_t box;
    lv_area_t area;

    if (edit_knob >= OPENRIG_UI_TONE_KNOB_COUNT)
        return;
    lv_obj_get_coords(edit_slider, &box);
    lv_draw_rect_dsc_init(&style);
    area = box;
    area.x2 = box.x1 + ((OPENRIG_UI_EDIT_WIDTH * edit_shown) / 127) - 1;
    if (area.x2 >= area.x1)
    {
        style.bg_color = lv_color_hex((tone_knob_def[edit_knob].parameter == OPENRIG_PARAM_VOLUME) ?
                                      OPENRIG_UI_COLOR_VOLUME : OPENRIG_UI_COLOR_ACCENT);
        lv_draw_rect(lv_event_get_draw_ctx(event), &style, &area);
    }
    area.x1 = box.x1 + (((OPENRIG_UI_EDIT_WIDTH - OPENRIG_UI_EDIT_EDGE) * edit_shown) / 127);
    area.x2 = area.x1 + OPENRIG_UI_EDIT_EDGE - 1;
    style.bg_color = lv_color_hex(OPENRIG_UI_COLOR_TEXT);
    lv_draw_rect(lv_event_get_draw_ctx(event), &style, &area);
}

static void openrig_ui_edit_show(uint8_t value)
{
    lv_area_t area;
    char text[8];

    lv_obj_get_coords(edit_slider, &area);
    area.x2 = LV_MIN(area.x2, area.x1 + ((OPENRIG_UI_EDIT_WIDTH * LV_MAX(value, edit_shown)) / 127) +
                              OPENRIG_UI_EDIT_EDGE);
    area.x1 = LV_MAX(area.x1, area.x1 + ((OPENRIG_UI_EDIT_WIDTH * LV_MIN(value, edit_shown)) / 127) -
                              OPENRIG_UI_EDIT_EDGE);
    edit_shown = value;
    lv_obj_invalidate_area(edit_slider, &area);
    snprintf(text, sizeof(text), "%u", openrig_ui_percent(value));
    openrig_ui_set_text_if_changed(edit_value, text);
}

static void openrig_ui_edit_set(int value)
{
    value = (value < 0) ? 0 : ((value > 127) ? 127 : value);
    if (value == edit_shown)
        return;
    openrig_ui_edit_show((uint8_t)value);
    openrig_usb_set_parameter(tone_knob_def[edit_knob].parameter, (uint8_t)value);
}

static void openrig_ui_edit_close(void)
{
    if (edit_knob >= OPENRIG_UI_TONE_KNOB_COUNT)
        return;
    openrig_ui_set_text_color(meter_name[edit_knob], OPENRIG_UI_COLOR_MUTED);
    edit_knob = OPENRIG_UI_NOTHING_SHOWN;
    edit_dragging = 0;
    edit_held = 0;
    openrig_ui_set_hidden(edit_panel, 1);
    openrig_ui_set_hidden(meter_frame, 1);
    lv_obj_set_pos(clip_badge, 634, 206);
}

// A tap on a tone value opens its slider, a tap on the same one closes it
static void openrig_ui_meter_event(lv_event_t* event)
{
    const uint8_t* knob = lv_event_get_user_data(event);
    uint8_t parameter = tone_knob_def[*knob].parameter;
    uint8_t again = *knob == edit_knob;

    if (lv_event_get_code(event) == LV_EVENT_PRESSED)
    {
        swiped = 0;
        return;
    }
    if (swiped)
        return;
    openrig_ui_edit_close();
    if (again || !shown_valid || !shown.connected || !shown.parameters_known || !shown.parameter_valid[parameter])
        return;

    edit_knob = *knob;
    edit_slot = shown.active_slot;
    edit_shown = shown.parameters[parameter];
    edit_touch_ms = openrig_ui_now_ms();
    lv_label_set_text(edit_name, tone_knob_def[edit_knob].name);
    openrig_ui_edit_show(edit_shown);
    openrig_ui_set_text_color(meter_name[edit_knob], OPENRIG_UI_COLOR_TEXT);
    lv_obj_set_x(meter_frame, (edit_knob * OPENRIG_UI_METER_STEP) + 3);
    openrig_ui_set_hidden(meter_frame, 0);
    openrig_ui_set_hidden(edit_panel, 0);
#if !CONFIG_TONEX_CONTROLLER_IK_STAGE
    // off the slider
    lv_obj_set_pos(clip_badge, 70, 0);
#endif
}

// The value moves by as much as the finger does, so that a touch alone cannot make the pedal loud
static void openrig_ui_edit_slider_event(lv_event_t* event)
{
    lv_event_code_t code = lv_event_get_code(event);
    lv_point_t point;

    edit_held = (code == LV_EVENT_PRESSED) || (code == LV_EVENT_PRESSING);
    edit_touch_ms = openrig_ui_now_ms();
    if (!edit_held)
    {
        edit_dragging = 0;
        return;
    }
    // closed under the finger, for example by a footswitch
    if (edit_knob >= OPENRIG_UI_TONE_KNOB_COUNT)
        return;

    lv_indev_get_point(lv_indev_get_act(), &point);
    if (code == LV_EVENT_PRESSED)
    {
        edit_start_x = point.x;
        edit_dragging = 0;
        return;
    }
    if (!edit_dragging)
    {
        if (abs(point.x - edit_start_x) < OPENRIG_UI_DRAG_START)
            return;
        edit_dragging = 1;
        edit_start_x = point.x;
        edit_start_value = edit_shown;
    }
    openrig_ui_edit_set(edit_start_value + (((point.x - edit_start_x) * 127) / OPENRIG_UI_EDIT_WIDTH));
}

// One per cent, again and again while held
static void openrig_ui_edit_step_event(lv_event_t* event)
{
    const int8_t* step = lv_event_get_user_data(event);
    lv_event_code_t code = lv_event_get_code(event);
    int percent;

    edit_held = (code != LV_EVENT_RELEASED) && (code != LV_EVENT_PRESS_LOST);
    edit_touch_ms = openrig_ui_now_ms();
    if (!edit_held || (edit_knob >= OPENRIG_UI_TONE_KNOB_COUNT))
        return;
    percent = (int)openrig_ui_percent(edit_shown) + *step;
    if ((percent >= 0) && (percent <= 100))
        openrig_ui_edit_set(((percent * 127) + 99) / 100);
}

static void openrig_ui_refresh_edit(const OpenRigStatus* status, uint8_t ready)
{
    uint8_t value;

    if (edit_knob >= OPENRIG_UI_TONE_KNOB_COUNT)
        return;
    // another preset: its name matters more now
    if (!ready || (status->active_slot != edit_slot) ||
        (!edit_held && ((openrig_ui_now_ms() - edit_touch_ms) >= OPENRIG_UI_EDIT_CLOSE_MS)))
    {
        openrig_ui_edit_close();
        return;
    }
    value = status->parameters[tone_knob_def[edit_knob].parameter];
    if (!edit_held && status->parameters_known && (value != edit_shown))
        openrig_ui_edit_show(value);
}

static void openrig_ui_create_edit_step(lv_coord_t x, int8_t* step)
{
    static const lv_event_code_t codes[] =
    {
        LV_EVENT_PRESSED, LV_EVENT_LONG_PRESSED, LV_EVENT_LONG_PRESSED_REPEAT, LV_EVENT_RELEASED, LV_EVENT_PRESS_LOST
    };
    lv_obj_t* button = openrig_ui_box(edit_panel, x, OPENRIG_UI_EDIT_STEP_Y, 88, OPENRIG_UI_EDIT_STEP_H,
                                      OPENRIG_UI_COLOR_PANEL, 0);

    lv_obj_set_style_bg_color(button, lv_color_hex(OPENRIG_UI_COLOR_LINE), LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_add_flag(button, LV_OBJ_FLAG_CLICKABLE);
    for (uint8_t index = 0; index < (sizeof(codes) / sizeof(codes[0])); index++)
        lv_obj_add_event_cb(button, openrig_ui_edit_step_event, codes[index], step);
    openrig_ui_box(button, 26, (OPENRIG_UI_EDIT_STEP_H / 2) - 4, 36, 8, OPENRIG_UI_COLOR_TEXT, 0);
    if (*step > 0)
        openrig_ui_box(button, 40, (OPENRIG_UI_EDIT_STEP_H / 2) - 18, 8, 36, OPENRIG_UI_COLOR_TEXT, 0);
}

static void openrig_ui_create_edit(void)
{
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    // covers the number, the name and the amp, above the bars
    edit_panel = openrig_ui_box(stage_panel, 0, OPENRIG_UI_EDIT_Y, 800, OPENRIG_UI_EDIT_HEIGHT, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(edit_panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(edit_panel, LV_OBJ_FLAG_GESTURE_BUBBLE);
    edit_name = openrig_ui_label(edit_panel, &openrig_bold_44, OPENRIG_UI_COLOR_TEXT, 24, 34, 400, LV_TEXT_ALIGN_LEFT);
    edit_value = openrig_ui_label(edit_panel, &openrig_bold_62, OPENRIG_UI_COLOR_TEXT, 560, 22, 216,
                                  LV_TEXT_ALIGN_RIGHT);
    openrig_ui_create_edit_step(24, &edit_step[0]);
    openrig_ui_create_edit_step(688, &edit_step[1]);
    edit_slider = openrig_ui_box(edit_panel, 120, OPENRIG_UI_EDIT_STEP_Y, OPENRIG_UI_EDIT_WIDTH, OPENRIG_UI_EDIT_STEP_H,
                                 OPENRIG_UI_COLOR_PANEL, 0);
#else
    // covers the name of the preset
    edit_panel = openrig_ui_box(stage_panel, OPENRIG_UI_NAME_X - 4, 0, 478, OPENRIG_UI_EDIT_HEIGHT,
                                OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(edit_panel, LV_OBJ_FLAG_CLICKABLE);
    // a drag on the slider is not a swipe to the next preset
    lv_obj_clear_flag(edit_panel, LV_OBJ_FLAG_GESTURE_BUBBLE);
    edit_name = openrig_ui_label(edit_panel, &openrig_bold_62, OPENRIG_UI_COLOR_TEXT, 4, 14, 270, LV_TEXT_ALIGN_LEFT);
    edit_value = openrig_ui_label(edit_panel, &openrig_font_name, OPENRIG_UI_COLOR_TEXT, 274, 0, 200,
                                  LV_TEXT_ALIGN_RIGHT);
    openrig_ui_create_edit_step(6, &edit_step[0]);
    openrig_ui_create_edit_step(386, &edit_step[1]);

    edit_slider = openrig_ui_box(edit_panel, 98, 104, OPENRIG_UI_EDIT_WIDTH, 128, OPENRIG_UI_COLOR_PANEL, 0);
#endif
    lv_obj_add_flag(edit_slider, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(edit_slider, openrig_ui_edit_draw, LV_EVENT_DRAW_MAIN_END, NULL);
    lv_obj_add_event_cb(edit_slider, openrig_ui_edit_slider_event, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(edit_slider, openrig_ui_edit_slider_event, LV_EVENT_PRESSING, NULL);
    lv_obj_add_event_cb(edit_slider, openrig_ui_edit_slider_event, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(edit_slider, openrig_ui_edit_slider_event, LV_EVENT_PRESS_LOST, NULL);
    lv_obj_add_flag(edit_panel, LV_OBJ_FLAG_HIDDEN);
}

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
// The picture of an effect, like the pedals of the original controller. The amp is the picture of the preset.
static uint8_t openrig_ui_pedal_picture(uint8_t category, uint8_t slot)
{
    // the order of the skins partition: 28 amps, then the pedals
    switch (category)
    {
        case 1: return 29;      // black Boss
        case 2: return 44;      // gold MXR
        case 4: return 41;      // black MXR, two knobs a row
        case 6: return 34;      // blue Ibanez
        case 9: return 30;      // silver Boss
        case 10: return 35;     // dark blue Ibanez
        case 32: return openrig_settings_skin(slot);
        default: return OPENRIG_SKIN_NONE;
    }
}

// The cabinet has no picture: a grille cloth is drawn instead
// A 2x12 guitar cabinet, drawn: tolex with light piping, the grille cloth and two speakers behind it
static lv_obj_t* openrig_ui_cab(lv_obj_t* parent, lv_coord_t height)
{
    lv_coord_t width = (height * 3) / 4;
    lv_coord_t edge = (width / 10) + 1;
    lv_coord_t cloth_w = width - (2 * edge);
    lv_coord_t cloth_h = height - (2 * edge) - (height / 10);
    lv_coord_t speaker = ((cloth_h / 2) - 4 < cloth_w - 6) ? (cloth_h / 2) - 4 : cloth_w - 6;
    lv_obj_t* cab = openrig_ui_box(parent, 0, 0, width, height, 0x1A1714, 0);
    lv_obj_t* cloth = openrig_ui_box(cab, edge - 2, edge - 2 + (height / 10), cloth_w, cloth_h, 0x3B2A22, 0);
    lv_obj_t* logo = openrig_ui_box(cab, (width / 2) - (width / 6) - 2, (height / 20) - 1, width / 3, height / 28 + 2,
                                    0xB8AFA4, 0);

    lv_obj_set_style_radius(cab, 5, LV_PART_MAIN);
    lv_obj_set_style_border_color(cab, lv_color_hex(0x6B6259), LV_PART_MAIN);
    lv_obj_set_style_border_width(cab, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(cloth, 3, LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(cloth, lv_color_hex(0x241913), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(cloth, LV_GRAD_DIR_VER, LV_PART_MAIN);
    lv_obj_set_style_radius(logo, 2, LV_PART_MAIN);
    for (uint8_t index = 0; index < 2; index++)
    {
        lv_coord_t y = (index == 0) ? ((cloth_h / 2) - speaker) / 2 : (cloth_h / 2) + (((cloth_h / 2) - speaker) / 2);
        lv_obj_t* cone = openrig_ui_box(cloth, (cloth_w - speaker) / 2, y, speaker, speaker, 0x17120F, 0);
        lv_obj_t* cap = openrig_ui_box(cone, 0, 0, speaker / 3, speaker / 3, 0x2C2420, 0);

        lv_obj_set_style_radius(cone, LV_RADIUS_CIRCLE, LV_PART_MAIN);
        lv_obj_set_style_border_color(cone, lv_color_hex(0x5A4A40), LV_PART_MAIN);
        lv_obj_set_style_border_width(cone, 2, LV_PART_MAIN);
        lv_obj_set_style_radius(cap, LV_RADIUS_CIRCLE, LV_PART_MAIN);
        lv_obj_center(cap);
    }
    lv_obj_center(cab);
    lv_obj_clear_flag(cab, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(cab, LV_OBJ_FLAG_HIDDEN);
    return cab;
}

// Shows the picture of a block; 0 when there is none
static uint8_t openrig_ui_show_pedal(lv_obj_t* image, lv_obj_t* cab, OpenRigSkin* skin, uint8_t category, uint8_t slot,
                                     uint16_t width, uint16_t height)
{
    uint8_t picture = openrig_ui_pedal_picture(category, slot);
    uint8_t shown = (picture != OPENRIG_SKIN_NONE) && openrig_skin_load(skin, picture, width, height);

    if (shown)
    {
        lv_img_set_src(image, &skin->image);
        lv_obj_center(image);
    }
    openrig_ui_set_hidden(image, !shown);
    if (cab != NULL)
        openrig_ui_set_hidden(cab, shown || (category != 33));
    return shown;
}

static lv_obj_t* openrig_ui_tile_image(lv_obj_t* parent)
{
    lv_obj_t* image = lv_img_create(parent);

    lv_obj_clear_flag(image, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(image, LV_OBJ_FLAG_HIDDEN);
    return image;
}

static void openrig_ui_style_tile(lv_obj_t* card, lv_obj_t* image, lv_obj_t* cab, lv_obj_t* label, uint8_t on)
{
    // a switched off effect is dimmed, like an unlit pedal
    lv_obj_set_style_img_opa(image, on ? LV_OPA_COVER : LV_OPA_40, LV_PART_MAIN);
    // no opacity here: it makes LVGL draw the cab in a layer of its own
    if (lv_obj_get_child_cnt(cab) > 0)
    {
        lv_obj_t* cloth = lv_obj_get_child(cab, 0);

        lv_obj_set_style_bg_color(cab, lv_color_hex(on ? 0x1A1714 : 0x0E0C0B), LV_PART_MAIN);
        lv_obj_set_style_bg_color(cloth, lv_color_hex(on ? 0x3B2A22 : 0x1A120E), LV_PART_MAIN);
        lv_obj_set_style_bg_grad_color(cloth, lv_color_hex(on ? 0x241913 : 0x110B09), LV_PART_MAIN);
        lv_obj_set_style_border_color(cab, lv_color_hex(on ? 0x6B6259 : 0x2E2A26), LV_PART_MAIN);
        if (lv_obj_get_child_cnt(cab) > 1)
            lv_obj_set_style_bg_color(lv_obj_get_child(cab, 1), lv_color_hex(on ? 0xB8AFA4 : 0x3A3530), LV_PART_MAIN);
    }
    lv_obj_set_style_border_color(card, lv_color_hex(on ? OPENRIG_UI_COLOR_LINE : 0x1C1814), LV_PART_MAIN);
    if (label != NULL)
        openrig_ui_set_text_color(label, on ? OPENRIG_UI_COLOR_TEXT : OPENRIG_UI_COLOR_ICON_OFF);
}

static void openrig_ui_create_stage(lv_obj_t* screen)
{
    stage_panel = openrig_ui_box(screen, 0, 0, 800, OPENRIG_UI_VIEW_HEIGHT, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(stage_panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(stage_panel, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(stage_panel, openrig_ui_stage_gesture, LV_EVENT_GESTURE, NULL);

    // the stage layout: a huge number, the name on two lines beside it, the amp top right
    // the digits from the top of the name to the tempo line, a little closer together
    preset_number_label = openrig_ui_label(stage_panel, &openrig_bold_160, OPENRIG_UI_COLOR_ACCENT, 10, -8, 222,
                                           LV_TEXT_ALIGN_LEFT);
    // never wrapped: "04", the widest number, would lose its second digit
    lv_label_set_long_mode(preset_number_label, LV_LABEL_LONG_CLIP);
    lv_obj_set_style_text_letter_space(preset_number_label, -9, LV_PART_MAIN);
    lv_obj_set_height(preset_number_label, 172);
    preset_name_label = openrig_ui_label(stage_panel, &openrig_bold_36, OPENRIG_UI_COLOR_TEXT, OPENRIG_UI_TEXT_X, 22,
                                         OPENRIG_UI_NAME_W, LV_TEXT_ALIGN_LEFT);
    amp_name_label = openrig_ui_label(stage_panel, &openrig_medium_16, OPENRIG_UI_COLOR_MUTED, OPENRIG_UI_TEXT_X + 2,
                                      110, OPENRIG_UI_NAME_W, LV_TEXT_ALIGN_LEFT);
    bpm_label = openrig_ui_label(stage_panel, &openrig_medium_16, OPENRIG_UI_COLOR_MUTED, OPENRIG_UI_TEXT_X + 2, 132,
                                 90, LV_TEXT_ALIGN_LEFT);
    beat_dot = openrig_ui_box(stage_panel, 290, 137, 10, 10, OPENRIG_UI_COLOR_LINE, 0);
    lv_obj_set_style_radius(beat_dot, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_add_flag(beat_dot, LV_OBJ_FLAG_HIDDEN);
    bt_label = openrig_ui_label(stage_panel, &lv_font_montserrat_24, OPENRIG_UI_COLOR_ICON_OFF, 382, 132, 32,
                                LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(bt_label, LV_SYMBOL_BLUETOOTH);
    wifi_label = openrig_ui_label(stage_panel, &lv_font_montserrat_24, OPENRIG_UI_COLOR_ICON_OFF, 344, 132, 36,
                                  LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(wifi_label, LV_SYMBOL_WIFI);
    bypass_badge = openrig_ui_badge(stage_panel, OPENRIG_UI_TEXT_X, 106, 130, "BYPASS");

    // the amp, without a frame: a hold chooses its picture
    skin_card = openrig_ui_box(stage_panel, OPENRIG_UI_AMP_X, OPENRIG_UI_AMP_Y, OPENRIG_UI_AMP_W, OPENRIG_UI_AMP_H,
                               OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(skin_card, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(skin_card, openrig_ui_skin_event, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(skin_card, openrig_ui_skin_event, LV_EVENT_LONG_PRESSED, NULL);
    skin_image = openrig_ui_icon(skin_card, openrig_icon_large[OPENRIG_ICON_AMP], 0, 0);
    lv_obj_set_style_img_recolor(skin_image, lv_color_hex(OPENRIG_UI_COLOR_ICON_OFF), LV_PART_MAIN);
    skin_hint_label = openrig_ui_label(skin_card, &openrig_bold_18, OPENRIG_UI_COLOR_MUTED, 0, 96, OPENRIG_UI_AMP_W,
                                       LV_TEXT_ALIGN_CENTER);
    openrig_ui_bind(skin_hint_label, TR_HOLD_PICTURE);

    // the touch areas are larger than the bars and leave no gaps
    meter_panel = openrig_ui_box(stage_panel, OPENRIG_UI_METER_X - 4, OPENRIG_UI_METER_Y - 4,
                                 (OPENRIG_UI_STAGE_KNOBS * OPENRIG_UI_METER_STEP) + 8, 70, OPENRIG_UI_COLOR_BG, 0);
    for (uint8_t index = 0; index < OPENRIG_UI_STAGE_KNOBS; index++)
    {
        lv_obj_t* zone = openrig_ui_box(meter_panel, 4 + (index * OPENRIG_UI_METER_STEP) - 4, 0, OPENRIG_UI_METER_STEP, 70,
                                        OPENRIG_UI_COLOR_BG, 0);
        lv_obj_t* track = openrig_ui_box(zone, 4, 4, OPENRIG_UI_METER_WIDTH, 34, OPENRIG_UI_COLOR_LINE, 0);

        meter_context[index] = index;
        lv_obj_add_flag(zone, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(zone, openrig_ui_meter_event, LV_EVENT_PRESSED, &meter_context[index]);
        lv_obj_add_event_cb(zone, openrig_ui_meter_event, LV_EVENT_CLICKED, &meter_context[index]);
        meter_fill[index] = openrig_ui_box(track, 0, 0, 0, 34,
                                           (tone_knob_def[index].parameter == OPENRIG_PARAM_VOLUME) ?
                                           OPENRIG_UI_COLOR_VOLUME : OPENRIG_UI_COLOR_ACCENT, 0);
        meter_value[index] = openrig_ui_label(track, &openrig_bold_28, OPENRIG_UI_COLOR_TEXT, 0, 0, OPENRIG_UI_METER_WIDTH,
                                              LV_TEXT_ALIGN_CENTER);
        meter_shown[index] = OPENRIG_UI_NOTHING_SHOWN;
        meter_name[index] = openrig_ui_label(zone, &openrig_bold_18, OPENRIG_UI_COLOR_MUTED, 4, 40, OPENRIG_UI_METER_WIDTH,
                                             LV_TEXT_ALIGN_CENTER);
        lv_label_set_text(meter_name[index], tone_knob_def[index].name);
    }
    meter_frame = openrig_ui_box(meter_panel, 4, 4, OPENRIG_UI_METER_WIDTH, 34, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(meter_frame, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_color(meter_frame, lv_color_hex(OPENRIG_UI_COLOR_TEXT), LV_PART_MAIN);
    lv_obj_set_style_border_width(meter_frame, 3, LV_PART_MAIN);
    lv_obj_add_flag(meter_frame, LV_OBJ_FLAG_HIDDEN);
    openrig_ui_create_edit();

    chain_panel = openrig_ui_box(stage_panel, 0, OPENRIG_UI_CHAIN_Y, 800, OPENRIG_UI_TILE_HEIGHT + 26, OPENRIG_UI_COLOR_BG, 0);
    for (uint8_t index = 0; index < OPENRIG_BLOCK_COUNT; index++)
    {
        // wider than the tile, for the label under it
        lv_obj_t* zone = openrig_ui_box(chain_panel, 0, 0, 96, OPENRIG_UI_TILE_HEIGHT + 26, OPENRIG_UI_COLOR_BG, 0);
        lv_obj_t* card = openrig_ui_box(zone, (96 - OPENRIG_UI_TILE_WIDTH) / 2, 0, OPENRIG_UI_TILE_WIDTH,
                                        OPENRIG_UI_TILE_HEIGHT, OPENRIG_UI_COLOR_PANEL, 0);

        lv_obj_set_style_radius(card, 8, LV_PART_MAIN);
        lv_obj_set_style_border_width(card, 2, LV_PART_MAIN);
        lv_obj_clear_flag(card, LV_OBJ_FLAG_CLICKABLE);
        chain_chip[index] = zone;
        chain_icon[index] = card;
        chain_image[index] = openrig_ui_tile_image(card);
        chain_cab[index] = openrig_ui_cab(card, OPENRIG_UI_TILE_HEIGHT - 20);
        chain_label[index] = openrig_ui_label(zone, &openrig_bold_18, OPENRIG_UI_COLOR_TEXT, 0, OPENRIG_UI_TILE_HEIGHT + 2,
                                              96, LV_TEXT_ALIGN_CENTER);
        chain_tile[index].id = OPENRIG_UI_NOTHING_SHOWN;
        openrig_ui_add_block_events(zone, &chain_tile[index]);
        lv_obj_add_flag(zone, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_add_flag(chain_panel, LV_OBJ_FLAG_HIDDEN);
}
#else
static void openrig_ui_create_stage(lv_obj_t* screen)
{
    stage_panel = openrig_ui_box(screen, 0, 0, 800, OPENRIG_UI_VIEW_HEIGHT, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(stage_panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(stage_panel, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(stage_panel, openrig_ui_stage_gesture, LV_EVENT_GESTURE, NULL);

    skin_card = openrig_ui_box(stage_panel, 0, 0, 300, 300, OPENRIG_UI_COLOR_ACCENT, 0);
    lv_obj_add_flag(skin_card, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(skin_card, openrig_ui_skin_event, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(skin_card, openrig_ui_skin_event, LV_EVENT_LONG_PRESSED, NULL);
    preset_number_label = openrig_ui_label(skin_card, &openrig_font_number, OPENRIG_UI_COLOR_BG, 0, -17, 300,
                                           LV_TEXT_ALIGN_CENTER);
    skin_image = openrig_ui_icon(skin_card, openrig_icon_large[OPENRIG_ICON_AMP], 0, 0);
    lv_obj_set_style_img_recolor(skin_image, lv_color_hex(OPENRIG_UI_COLOR_BG), LV_PART_MAIN);
    skin_hint_label = openrig_ui_label(skin_card, &openrig_bold_18, OPENRIG_UI_COLOR_BG, 0, 264, 300,
                                       LV_TEXT_ALIGN_CENTER);
    openrig_ui_bind(skin_hint_label, TR_HOLD_PICTURE);

    preset_name_label = openrig_ui_label(stage_panel, &openrig_font_name, OPENRIG_UI_COLOR_TEXT, OPENRIG_UI_NAME_X, 2,
                                         OPENRIG_UI_NAME_WIDTH, LV_TEXT_ALIGN_LEFT);
    amp_name_label = openrig_ui_label(stage_panel, &openrig_bold_28, OPENRIG_UI_COLOR_MUTED, OPENRIG_UI_NAME_X + 2, 207,
                                      424, LV_TEXT_ALIGN_LEFT);
    bt_label = openrig_ui_label(stage_panel, &lv_font_montserrat_30, OPENRIG_UI_COLOR_ICON_OFF, 762, 206, 32,
                                LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(bt_label, LV_SYMBOL_BLUETOOTH);
    bypass_badge = openrig_ui_badge(stage_panel, OPENRIG_UI_NAME_X + 2, 206, 130, "BYPASS");

    // the touch areas are larger than the bars and leave no gaps
    meter_panel = openrig_ui_box(stage_panel, OPENRIG_UI_NAME_X - 1, 242, 474, 64, OPENRIG_UI_COLOR_BG, 0);
    for (uint8_t index = 0; index < OPENRIG_UI_TONE_KNOB_COUNT; index++)
    {
        lv_obj_t* zone = openrig_ui_box(meter_panel, index * 94, 0, 94, 64, OPENRIG_UI_COLOR_BG, 0);
        lv_obj_t* track = openrig_ui_box(zone, 3, 4, 88, 34, OPENRIG_UI_COLOR_LINE, 0);

        meter_context[index] = index;
        lv_obj_add_flag(zone, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(zone, openrig_ui_meter_event, LV_EVENT_PRESSED, &meter_context[index]);
        lv_obj_add_event_cb(zone, openrig_ui_meter_event, LV_EVENT_CLICKED, &meter_context[index]);
        meter_fill[index] = openrig_ui_box(track, 0, 0, 0, 34,
                                           (tone_knob_def[index].parameter == OPENRIG_PARAM_VOLUME) ?
                                           OPENRIG_UI_COLOR_VOLUME : OPENRIG_UI_COLOR_ACCENT, 0);
        meter_value[index] = openrig_ui_label(track, &openrig_bold_28, OPENRIG_UI_COLOR_TEXT, 0, 0, 88,
                                              LV_TEXT_ALIGN_CENTER);
        meter_shown[index] = OPENRIG_UI_NOTHING_SHOWN;
        meter_name[index] = openrig_ui_label(zone, &openrig_bold_18, OPENRIG_UI_COLOR_MUTED, 3, 39, 88,
                                             LV_TEXT_ALIGN_CENTER);
        lv_label_set_text(meter_name[index], tone_knob_def[index].name);
    }
    meter_frame = openrig_ui_box(meter_panel, 3, 4, 88, 34, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(meter_frame, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_color(meter_frame, lv_color_hex(OPENRIG_UI_COLOR_TEXT), LV_PART_MAIN);
    lv_obj_set_style_border_width(meter_frame, 3, LV_PART_MAIN);
    lv_obj_add_flag(meter_frame, LV_OBJ_FLAG_HIDDEN);
    openrig_ui_create_edit();

    chain_panel = openrig_ui_box(stage_panel, 0, 308, 800, OPENRIG_UI_CHAIN_HEIGHT, OPENRIG_UI_COLOR_BG, 0);
    for (uint8_t index = 0; index < OPENRIG_BLOCK_COUNT; index++)
    {
        chain_chip[index] = openrig_ui_box(chain_panel, 0, 0, 50, OPENRIG_UI_CHAIN_HEIGHT, OPENRIG_UI_COLOR_PANEL, 0);
        chain_icon[index] = openrig_ui_icon(chain_chip[index], openrig_icon_small[OPENRIG_ICON_UNKNOWN], 0, 0);
        chain_label[index] = openrig_ui_label(chain_chip[index], &openrig_bold_22, OPENRIG_UI_COLOR_TEXT, 0, 0, 50,
                                              LV_TEXT_ALIGN_CENTER);
        chain_tile[index].id = OPENRIG_UI_NOTHING_SHOWN;
        openrig_ui_add_block_events(chain_chip[index], &chain_tile[index]);
    }
    lv_obj_add_flag(chain_panel, LV_OBJ_FLAG_HIDDEN);
}
#endif

static void openrig_ui_show_preset_page(uint8_t page)
{
    preset_page = page;
    for (uint8_t index = 0; index < OPENRIG_UI_PRESET_PAGES; index++)
        openrig_ui_set_bg_color(preset_dot[index], (index == page) ? OPENRIG_UI_COLOR_ACCENT : OPENRIG_UI_COLOR_LINE);
}

static void openrig_ui_preset_gesture(lv_event_t* event)
{
    lv_dir_t direction = lv_indev_get_gesture_dir(lv_indev_get_act());

    (void)event;
    if ((direction != LV_DIR_LEFT) && (direction != LV_DIR_RIGHT))
        return;
    // the tile under the finger must not be chosen on release
    lv_indev_wait_release(lv_indev_get_act());
    if (preset_pages > 1)
        openrig_ui_show_preset_page((uint8_t)((preset_page + preset_pages + ((direction == LV_DIR_LEFT) ? 1 : -1)) %
                                              preset_pages));
}

// Six large tiles a page, only of the slots that hold a preset
static void openrig_ui_create_presets(lv_obj_t* screen)
{
    preset_panel = openrig_ui_box(screen, 0, 0, 800, OPENRIG_UI_VIEW_HEIGHT, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(preset_panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(preset_panel, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(preset_panel, openrig_ui_preset_gesture, LV_EVENT_GESTURE, NULL);
    preset_message_label = openrig_ui_label(preset_panel, &openrig_bold_28, OPENRIG_UI_COLOR_MUTED, 0, 190, 800,
                                            LV_TEXT_ALIGN_CENTER);

    for (uint8_t tile = 0; tile < OPENRIG_UI_PRESET_TILES; tile++)
    {
        lv_obj_t* card = openrig_ui_box(preset_panel, 2 + ((tile % 3) * 267), (tile / 3) * 204, 262, 199,
                                        OPENRIG_UI_COLOR_PANEL, 0);

        preset_card[tile] = card;
        preset_tile_slot[tile] = OPENRIG_UI_NOTHING_SHOWN;
        preset_tile_skin[tile] = OPENRIG_UI_SKIN_NOT_SHOWN;
        lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_event_cb(card, openrig_ui_preset_event, LV_EVENT_CLICKED, &preset_tile_slot[tile]);
        preset_number[tile] = openrig_ui_label(card, &openrig_bold_62, OPENRIG_UI_COLOR_ACCENT, 14, 4, 84,
                                               LV_TEXT_ALIGN_LEFT);
        preset_image[tile] = lv_img_create(card);
        preset_tile_name[tile] = openrig_ui_label(card, &openrig_bold_36, OPENRIG_UI_COLOR_TEXT, 14, 92, 242,
                                                  LV_TEXT_ALIGN_LEFT);
        lv_obj_set_height(preset_tile_name[tile], 92);
    }

    for (uint8_t page = 0; page < OPENRIG_UI_PRESET_PAGES; page++)
        preset_dot[page] = openrig_ui_box(preset_panel, 0, 411, 40, 6, OPENRIG_UI_COLOR_LINE, 0);
    openrig_ui_show_preset_page(0);
}

static void openrig_ui_create_blocks(lv_obj_t* screen)
{
    blocks_panel = openrig_ui_box(screen, 0, 0, 800, OPENRIG_UI_VIEW_HEIGHT, OPENRIG_UI_COLOR_BG, 0);
    block_loading_label = openrig_ui_label(blocks_panel, &openrig_bold_28, OPENRIG_UI_COLOR_MUTED, 0, 190, 800,
                                           LV_TEXT_ALIGN_CENTER);
    for (uint8_t block = 0; block < OPENRIG_BLOCK_COUNT; block++)
    {
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
        // eight blocks: four a row, with the picture of the pedal
        lv_obj_t* card = openrig_ui_box(blocks_panel, 2 + ((block % 4) * 200), (block / 4) * 197, 196, 193,
                                        OPENRIG_UI_COLOR_PANEL, 0);

        block_card[block] = card;
        block_tile[block].id = OPENRIG_UI_NOTHING_SHOWN;
        lv_obj_set_style_border_width(card, 1, LV_PART_MAIN);
        lv_obj_add_flag(card, LV_OBJ_FLAG_HIDDEN);
        openrig_ui_add_block_events(card, &block_tile[block]);
        block_icon[block] = openrig_ui_box(card, 8, 6, 180, 104, OPENRIG_UI_COLOR_PANEL, 0);
        lv_obj_clear_flag(block_icon[block], LV_OBJ_FLAG_CLICKABLE);
        block_image[block] = openrig_ui_tile_image(block_icon[block]);
        block_cab[block] = openrig_ui_cab(block_icon[block], 96);
        block_category_label[block] = openrig_ui_label(card, &openrig_bold_22, OPENRIG_UI_COLOR_TEXT, 0, 114, 196,
                                                       LV_TEXT_ALIGN_CENTER);
        block_model_label[block] = openrig_ui_wrapped_label(card, &openrig_medium_16, OPENRIG_UI_COLOR_TEXT, 4,
                                                            146, 188, LV_TEXT_ALIGN_CENTER);
#else
        lv_obj_t* card = openrig_ui_box(blocks_panel, 2 + ((block % 7) * 114), (block / 7) * 197, 110, 193,
                                        OPENRIG_UI_COLOR_PANEL, 0);

        block_card[block] = card;
        block_tile[block].id = OPENRIG_UI_NOTHING_SHOWN;
        lv_obj_add_flag(card, LV_OBJ_FLAG_HIDDEN);
        openrig_ui_add_block_events(card, &block_tile[block]);
        block_icon[block] = openrig_ui_icon(card, openrig_icon_large[OPENRIG_ICON_UNKNOWN], (110 - 48) / 2, 20);
        block_category_label[block] = openrig_ui_label(card, &openrig_bold_22, OPENRIG_UI_COLOR_TEXT, 0, 82, 110,
                                                       LV_TEXT_ALIGN_CENTER);
        block_model_label[block] = openrig_ui_wrapped_label(card, &openrig_medium_16, OPENRIG_UI_COLOR_TEXT, 4,
                                                            126, OPENRIG_UI_BLOCK_NAME_WIDTH, LV_TEXT_ALIGN_CENTER);
#endif
    }
    block_hint_label = openrig_ui_label(blocks_panel, &openrig_bold_18, OPENRIG_UI_COLOR_MUTED, 0, 397, 800,
                                        LV_TEXT_ALIGN_CENTER);
    openrig_ui_bind(block_hint_label, TR_BLOCK_HINT);
    lv_obj_add_flag(block_hint_label, LV_OBJ_FLAG_HIDDEN);
}

static uint8_t page_context[OPENRIG_UI_PEDAL_PAGES] = { 0, 1 };

static void openrig_ui_ignore_event(lv_event_t* event)
{
    (void)event;
}

static void openrig_ui_page_event(lv_event_t* event)
{
    const uint8_t* page = lv_event_get_user_data(event);

    for (uint8_t index = 0; index < OPENRIG_UI_PEDAL_PAGES; index++)
    {
        if (index == *page)
            lv_obj_clear_flag(global_page[index], LV_OBJ_FLAG_HIDDEN);
        else
            lv_obj_add_flag(global_page[index], LV_OBJ_FLAG_HIDDEN);
    }
}

static void openrig_ui_swap_event(lv_event_t* event)
{
    (void)event;
    openrig_settings_set_swap_footswitches(!openrig_settings_swap_footswitches());
}

static const char* openrig_ui_action_name(const OpenRigActionName* action)
{
    return (action->name != NULL) ? action->name : openrig_tr(action->text);
}

// With "number_only" a preset is shown by its number, otherwise by its name too
static void openrig_ui_action_text(uint8_t action, uint8_t number_only, uint8_t short_text, char* text, size_t size)
{
    if ((action >= OPENRIG_ACTION_PRESET) && (action < (OPENRIG_ACTION_PRESET + OPENRIG_PRESET_COUNT)))
    {
        uint8_t slot = action - OPENRIG_ACTION_PRESET;

        if (number_only)
            snprintf(text, size, "Preset %u", (unsigned)slot + 1);
        else
            snprintf(text, size, "%u. %s", (unsigned)slot + 1, shown_valid ? shown.preset[slot].name : "");
        return;
    }
    for (size_t index = 0; index < (sizeof(effect_name) / sizeof(effect_name[0])); index++)
    {
        if (effect_name[index].action == action)
        {
            // the small tiles have no room for "on/off"
            if (short_text)
                snprintf(text, size, "%s", openrig_ui_action_name(&effect_name[index]));
            else
                snprintf(text, size, openrig_tr(TR_E_ON_OFF), openrig_ui_action_name(&effect_name[index]));
            return;
        }
    }
    for (size_t index = 0; index < (sizeof(command_name) / sizeof(command_name[0])); index++)
    {
        if (command_name[index].action == action)
        {
            snprintf(text, size, "%s", openrig_ui_action_name(&command_name[index]));
            return;
        }
    }
    snprintf(text, size, "?");
}

static void openrig_ui_button_name(uint8_t button, char* text, size_t size)
{
    if (button < OPENRIG_BUTTON_PROGRAM)
        snprintf(text, size, "%s", openrig_tr(switch_name[button]));
    else
        snprintf(text, size, "Chocolate %u", (unsigned)(button - OPENRIG_BUTTON_PROGRAM) + 1);
}

static void openrig_ui_show_action_page(uint8_t page)
{
    uint8_t current = openrig_button_action(action_button);
    uint8_t empty;
    size_t count = (page == 0) ? (sizeof(command_name) / sizeof(command_name[0])) :
                   ((page == 1) ? (sizeof(effect_name) / sizeof(effect_name[0])) : OPENRIG_PRESET_COUNT);
    char text[40];

    if (current == OPENRIG_ACTION_DEFAULT)
        current = OPENRIG_ACTION_PRESET + control_get_pc_map()[action_button - OPENRIG_BUTTON_PROGRAM];
    for (uint8_t index = 0; index < OPENRIG_UI_ACTION_PAGES; index++)
        openrig_ui_set_card_style(action_tab[index], index == page, 0);

    for (uint8_t tile = 0; tile < OPENRIG_UI_ACTION_TILES; tile++)
    {
        openrig_ui_set_hidden(action_card[tile], tile >= count);
        if (tile >= count)
            continue;
        if (page == 0)
            snprintf(text, sizeof(text), "%s", openrig_ui_action_name(&command_name[tile]));
        else if (page == 1)
            snprintf(text, sizeof(text), "%s", openrig_ui_action_name(&effect_name[tile]));
        else
            openrig_ui_action_text(OPENRIG_ACTION_PRESET + tile, 0, 0, text, sizeof(text));
        action_value[tile] = (page == 0) ? command_name[tile].action :
                             ((page == 1) ? effect_name[tile].action : (OPENRIG_ACTION_PRESET + tile));
        {
            static const lv_font_t* const fonts[] = { &openrig_bold_22, &openrig_bold_18 };
            lv_coord_t height;

            openrig_ui_fit_text(action_label[tile], text, 184, 76, fonts, 2, &height);
            lv_obj_set_height(action_label[tile], height);
            lv_obj_set_y(action_label[tile], (84 - height) / 2);
            lv_label_set_text(action_label[tile], text);
        }
        empty = (page == 2) && shown_valid && shown.presets_known && !(shown.preset[tile].flags & 1U);
        openrig_ui_set_card_style(action_card[tile], action_value[tile] == current, empty);
    }
}

static void openrig_ui_button_card_event(lv_event_t* event)
{
    const uint8_t* button = lv_event_get_user_data(event);
    uint8_t action = openrig_button_action(*button);
    char text[32];

    action_button = *button;
    openrig_ui_button_name(*button, text, sizeof(text));
    lv_label_set_text(actions_title, text);
    openrig_ui_show_action_page(((action == OPENRIG_ACTION_DEFAULT) || ((action >= OPENRIG_ACTION_PRESET) &&
                                 (action < OPENRIG_ACTION_EFFECT))) ? 2 : ((action >= OPENRIG_ACTION_EFFECT) ? 1 : 0));
    openrig_ui_set_hidden(actions_panel, 0);
}

static void openrig_ui_action_event(lv_event_t* event)
{
    const uint8_t* action = lv_event_get_user_data(event);

    openrig_button_set(action_button, *action);
    openrig_ui_set_hidden(actions_panel, 1);
}

static void openrig_ui_action_tab_event(lv_event_t* event)
{
    const uint8_t* page = lv_event_get_user_data(event);
    openrig_ui_show_action_page(*page);
}

static void openrig_ui_actions_back_event(lv_event_t* event)
{
    (void)event;
    openrig_ui_set_hidden(actions_panel, 1);
}

static void openrig_ui_buttons_open_event(lv_event_t* event)
{
    (void)event;
    openrig_button_last(&button_count_seen);
    button_marked = OPENRIG_UI_NOTHING_SHOWN;
    openrig_ui_set_hidden(buttons_panel, 0);
}

static void openrig_ui_buttons_back_event(lv_event_t* event)
{
    (void)event;
    openrig_ui_set_hidden(buttons_panel, 1);
}

static void openrig_ui_hold_event(lv_event_t* event)
{
    (void)event;
    openrig_settings_set_hold_seconds((openrig_settings_hold_seconds() % 3) + 1);
}

static void openrig_ui_buttons_reset_event(lv_event_t* event)
{
    (void)event;
    openrig_settings_reset_buttons();
}

static void openrig_ui_create_buttons(lv_obj_t* screen)
{
    static uint8_t tab_context[OPENRIG_UI_ACTION_PAGES] = { 0, 1, 2 };
    lv_obj_t* reset;

    buttons_panel = openrig_ui_box(screen, 0, 0, 800, 480, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(buttons_panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(buttons_panel, LV_OBJ_FLAG_GESTURE_BUBBLE);
    openrig_ui_bind(openrig_ui_label(buttons_panel, &openrig_bold_36, OPENRIG_UI_COLOR_TEXT, 12, 10, 224,
                                     LV_TEXT_ALIGN_LEFT), TR_BUTTONS);
    openrig_ui_bind(openrig_ui_label(buttons_panel, &openrig_bold_18, OPENRIG_UI_COLOR_MUTED, 240, 21, 396,
                                     LV_TEXT_ALIGN_LEFT), TR_FIND_BUTTON);
    openrig_ui_bind_button(openrig_ui_button(buttons_panel, 642, 2, 156, 62, &openrig_bold_22, "", openrig_ui_buttons_back_event, NULL, NULL), TR_BACK);

    for (uint8_t button = 0; button < OPENRIG_BUTTON_COUNT; button++)
    {
        uint8_t program = button - OPENRIG_BUTTON_PROGRAM;
        uint8_t is_switch = button < OPENRIG_BUTTON_PROGRAM;
        lv_coord_t x = 2 + (((is_switch ? button : program) % 4) * 200);
        lv_obj_t* card = openrig_ui_box(buttons_panel, x, is_switch ? 68 : (192 + ((program / 4) * 54)), 196,
                                        is_switch ? 92 : 50, OPENRIG_UI_COLOR_PANEL, 0);
        char text[24];

        button_card[button] = card;
        button_context[button] = button;
        lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(card, openrig_ui_button_card_event, LV_EVENT_CLICKED, &button_context[button]);
        button_caption[button] = openrig_ui_label(card, &openrig_bold_18, OPENRIG_UI_COLOR_ACCENT, 8, is_switch ? 8 : 14,
                                                  is_switch ? 180 : 28, LV_TEXT_ALIGN_LEFT);
        button_text[button] = openrig_ui_label(card, &openrig_bold_18, OPENRIG_UI_COLOR_TEXT, is_switch ? 8 : 38,
                                               is_switch ? 34 : 14, is_switch ? 184 : 156, LV_TEXT_ALIGN_LEFT);
        if (is_switch)
        {
            openrig_ui_bind(button_caption[button], switch_name[button]);
            lv_obj_set_height(button_text[button], 54);
        }
        else
        {
            snprintf(text, sizeof(text), "%u", (unsigned)program + 1);
            lv_label_set_text(button_caption[button], text);
        }
    }
    openrig_ui_bind(openrig_ui_label(buttons_panel, &openrig_bold_18, OPENRIG_UI_COLOR_MUTED, 12, 166, 780,
                                     LV_TEXT_ALIGN_LEFT), TR_CHOCOLATE);

    swap_button = openrig_ui_button(buttons_panel, 2, 414, 296, 64, &openrig_bold_22, "", openrig_ui_swap_event, NULL,
                                    &swap_label);
    openrig_ui_button(buttons_panel, 302, 414, 196, 64, &openrig_bold_22, "", openrig_ui_hold_event, NULL, &hold_label);
    reset = openrig_ui_button(buttons_panel, 502, 414, 296, 64, &openrig_bold_22, "",
                              openrig_ui_ignore_event, NULL, NULL);
    openrig_ui_bind_button(reset, TR_DEFAULTS);
    lv_obj_add_event_cb(reset, openrig_ui_buttons_reset_event, LV_EVENT_LONG_PRESSED, NULL);
    lv_obj_add_flag(buttons_panel, LV_OBJ_FLAG_HIDDEN);

    actions_panel = openrig_ui_box(screen, 0, 0, 800, 480, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(actions_panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(actions_panel, LV_OBJ_FLAG_GESTURE_BUBBLE);
    actions_title = openrig_ui_label(actions_panel, &openrig_bold_36, OPENRIG_UI_COLOR_TEXT, 12, 10, 620,
                                     LV_TEXT_ALIGN_LEFT);
    openrig_ui_bind_button(openrig_ui_button(actions_panel, 642, 2, 156, 62, &openrig_bold_22, "", openrig_ui_actions_back_event, NULL, NULL), TR_BACK);
    for (uint8_t tile = 0; tile < OPENRIG_UI_ACTION_TILES; tile++)
    {
        action_card[tile] = openrig_ui_box(actions_panel, 2 + ((tile % 4) * 200), 68 + ((tile / 4) * 88), 196, 84,
                                           OPENRIG_UI_COLOR_PANEL, 0);
        lv_obj_add_flag(action_card[tile], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(action_card[tile], openrig_ui_action_event, LV_EVENT_CLICKED, &action_value[tile]);
        action_label[tile] = openrig_ui_label(action_card[tile], &openrig_bold_22, OPENRIG_UI_COLOR_TEXT, 6, 28, 184,
                                              LV_TEXT_ALIGN_CENTER);
    }
    for (uint8_t page = 0; page < OPENRIG_UI_ACTION_PAGES; page++)
        action_tab[page] = openrig_ui_button(actions_panel, 2 + (page * 267), 422, 262, 56, &openrig_bold_22,
                                             "", openrig_ui_action_tab_event, &tab_context[page], NULL);
    for (uint8_t page = 0; page < OPENRIG_UI_ACTION_PAGES; page++)
        openrig_ui_bind_button(action_tab[page], action_page_name[page]);
    lv_obj_add_flag(actions_panel, LV_OBJ_FLAG_HIDDEN);
}

static void openrig_ui_refresh_buttons(void)
{
    uint8_t count;
    uint8_t last;
    char text[64];

    if (lv_obj_has_flag(buttons_panel, LV_OBJ_FLAG_HIDDEN))
        return;

    last = openrig_button_last(&count);
    if (count != button_count_seen)
    {
        button_count_seen = count;
        if (button_marked != last)
        {
            uint8_t before = button_marked;

            button_marked = last;
            for (uint8_t button = 0; button < OPENRIG_BUTTON_COUNT; button++)
            {
                if ((button != last) && (button != before))
                    continue;
                openrig_ui_set_card_style(button_card[button], button == last, 0);
                openrig_ui_set_text_color(button_caption[button], (button == last) ? OPENRIG_UI_COLOR_BG :
                                                                                     OPENRIG_UI_COLOR_ACCENT);
            }
        }
    }
    else if ((button_marked == OPENRIG_UI_NOTHING_SHOWN) &&
             (lv_color_to32(lv_obj_get_style_bg_color(button_card[last], LV_PART_MAIN)) ==
              lv_color_to32(lv_color_hex(OPENRIG_UI_COLOR_ACCENT))))
    {
        // the mark of an earlier visit
        openrig_ui_set_card_style(button_card[last], 0, 0);
        openrig_ui_set_text_color(button_caption[last], OPENRIG_UI_COLOR_ACCENT);
    }

    for (uint8_t button = 0; button < OPENRIG_BUTTON_COUNT; button++)
    {
        uint8_t action = openrig_button_action(button);

        if (action == OPENRIG_ACTION_DEFAULT)
            snprintf(text, sizeof(text), "Preset %u",
                     (unsigned)control_get_pc_map()[button - OPENRIG_BUTTON_PROGRAM] + 1);
        else
            openrig_ui_action_text(action, 1, button >= OPENRIG_BUTTON_PROGRAM, text, sizeof(text));
        if (strcmp(lv_label_get_text(button_text[button]), text) == 0)
            continue;
        if (button < OPENRIG_BUTTON_PROGRAM)
        {
            static const lv_font_t* const fonts[] = { &openrig_bold_22, &openrig_bold_18 };
            openrig_ui_fit_text(button_text[button], text, 184, 54, fonts, 2, NULL);
        }
        else
        {
            static const lv_font_t* const fonts[] = { &openrig_bold_18, &openrig_medium_16 };
            openrig_ui_fit_text(button_text[button], text, 156, 24, fonts, 2, NULL);
        }
        lv_label_set_text(button_text[button], text);
    }

    snprintf(text, sizeof(text), openrig_tr(TR_SWAP), openrig_tr(openrig_settings_swap_footswitches() ? TR_ON : TR_OFF));
    if (strcmp(lv_label_get_text(swap_label), text) != 0)
    {
        lv_label_set_text(swap_label, text);
        openrig_ui_set_card_style(swap_button, openrig_settings_swap_footswitches(), 0);
    }
    snprintf(text, sizeof(text), openrig_tr(TR_HOLD_TIME), openrig_settings_hold_seconds());
    openrig_ui_set_text_if_changed(hold_label, text);
}

#if !CONFIG_TONEX_CONTROLLER_IK_STAGE
static uint8_t openrig_ui_choice_index(const OpenRigChoice* choice, uint8_t value)
{
    uint8_t index = 0;

    while ((index < (choice->count - 1)) && (value > choice->value[index].upto))
        index++;
    return index;
}

static void openrig_ui_choice_event(lv_event_t* event)
{
    const uint8_t* context = lv_event_get_user_data(event);
    const OpenRigChoice* choice = &choice_def[*context >> 1];
    int8_t delta = (*context & 1) ? 1 : -1;
    uint8_t value;

    if (!shown_valid || !shown.parameters_known || !shown.parameter_valid[choice->parameter])
        return;
    value = shown.parameters[choice->parameter];

    if (choice->count == 0)
    {
        // a preset slot: skip the empty ones
        for (uint8_t attempt = 0; attempt < OPENRIG_PRESET_COUNT; attempt++)
        {
            value = (uint8_t)((value + OPENRIG_PRESET_COUNT + delta) % OPENRIG_PRESET_COUNT);
            if (!shown.presets_known || (shown.preset[value].flags & 1U))
                break;
        }
        openrig_usb_set_parameter(choice->parameter, value);
    }
    else if (choice->numbered)
    {
        openrig_usb_set_parameter(choice->parameter, (uint8_t)((value + choice->count + delta) % choice->count));
    }
    else
    {
        uint8_t index = openrig_ui_choice_index(choice, value);

        index = (uint8_t)((index + choice->count + delta) % choice->count);
        openrig_usb_set_parameter(choice->parameter, choice->value[index].send);
    }
}
#endif

static void __attribute__((unused)) openrig_ui_tuner_event(lv_event_t* event)
{
    (void)event;
    openrig_usb_set_tuner(1);
}

static void openrig_ui_language_open_event(lv_event_t* event)
{
    (void)event;
    openrig_ui_set_hidden(language_panel, 0);
}

static void openrig_ui_language_back_event(lv_event_t* event)
{
    (void)event;
    openrig_ui_set_hidden(language_panel, 1);
}

static void openrig_ui_language_event(lv_event_t* event)
{
    const uint8_t* language = lv_event_get_user_data(event);

    openrig_settings_set_language(*language);
    openrig_ui_set_hidden(language_panel, 1);
}

static void openrig_ui_create_language(lv_obj_t* screen)
{
    language_panel = openrig_ui_box(screen, 0, 0, 800, 480, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(language_panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(language_panel, LV_OBJ_FLAG_GESTURE_BUBBLE);
    openrig_ui_bind(openrig_ui_label(language_panel, &openrig_bold_36, OPENRIG_UI_COLOR_TEXT, 12, 10, 620,
                                     LV_TEXT_ALIGN_LEFT), TR_LANGUAGE);
    openrig_ui_bind_button(openrig_ui_button(language_panel, 642, 2, 156, 62, &openrig_bold_22, "",
                                             openrig_ui_language_back_event, NULL, NULL), TR_BACK);
    for (uint8_t language = 0; language < OPENRIG_LANG_COUNT; language++)
    {
        language_context[language] = language;
        language_card[language] = openrig_ui_button(language_panel, 2 + ((language % 3) * 267), 68 + ((language / 3) * 206),
                                                    262, 202, &openrig_bold_36, openrig_lang_name(language),
                                                    openrig_ui_language_event, &language_context[language], NULL);
    }
    lv_obj_add_flag(language_panel, LV_OBJ_FLAG_HIDDEN);
    language_shown = OPENRIG_UI_NOTHING_SHOWN;
}

// The phone panel can change it too, so this looks at the setting. Other texts are compared with
// what they show at every refresh and follow by themselves.
static void openrig_ui_refresh_language(void)
{
    uint8_t language = openrig_settings_language();

    if (language == language_shown)
        return;
    language_shown = language;
    for (uint8_t index = 0; index < bound_count; index++)
        openrig_ui_show_bound(&bound_label[index]);
    for (uint8_t index = 0; index < OPENRIG_LANG_COUNT; index++)
        openrig_ui_set_card_style(language_card[index], index == language, 0);
    editor_tile.id = OPENRIG_UI_NOTHING_SHOWN;
    tuner_shown_note = 0xFF;
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    wifi_shown = 0xFF;
#endif
    openrig_ui_set_hidden(actions_panel, 1);
}

static void openrig_ui_create_global(lv_obj_t* screen)
{
    global_panel = openrig_ui_box(screen, 0, 0, 800, OPENRIG_UI_VIEW_HEIGHT, OPENRIG_UI_COLOR_BG, 0);
    for (uint8_t page = 0; page < OPENRIG_UI_PEDAL_PAGES; page++)
        global_page[page] = openrig_ui_box(global_panel, 0, 0, 800, OPENRIG_UI_VIEW_HEIGHT, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(global_page[1], LV_OBJ_FLAG_HIDDEN);

    for (uint8_t index = 0; index < OPENRIG_UI_GLOBAL_SLIDER_COUNT; index++)
    {
        openrig_ui_create_bar(&global_bar[index], global_page[0], 2 + (index * 160), 0, 156, 212, &openrig_bold_18,
                              &openrig_bold_28, OPENRIG_UI_COLOR_ACCENT, OPENRIG_SLIDER_GLOBAL, index);
        openrig_ui_bind(global_bar[index].name, global_slider_def[index].text);
    }

    for (uint8_t index = 0; index < OPENRIG_UI_GLOBAL_TOGGLE_COUNT; index++)
    {
        lv_obj_t* name;

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
        // five in a row under the sliders: the four of the pedal and the Wi-Fi of the controller
        global_toggle[index] = openrig_ui_box(global_page[0], 2 + (index * 160), 218, 156, 148,
                                              OPENRIG_UI_COLOR_PANEL, 0);
#else
        global_toggle[index] = openrig_ui_box(global_page[0], 2 + (index * 133), 218, 130, 148,
                                              OPENRIG_UI_COLOR_PANEL, 0);
#endif
        lv_obj_add_flag(global_toggle[index], LV_OBJ_FLAG_CLICKABLE);
        global_toggle_context[index] = index;
        lv_obj_add_event_cb(global_toggle[index], openrig_ui_toggle_event, LV_EVENT_CLICKED,
                            &global_toggle_context[index]);
        name = openrig_ui_label(global_toggle[index], &openrig_bold_18, OPENRIG_UI_COLOR_TEXT, 4, 16,
                                lv_obj_get_style_width(global_toggle[index], LV_PART_MAIN) - 8, LV_TEXT_ALIGN_CENTER);
        lv_label_set_long_mode(name, LV_LABEL_LONG_WRAP);
        openrig_ui_bind(name, global_toggle_def[index].text);
        global_toggle_state[index] = openrig_ui_label(global_toggle[index], &openrig_bold_22, OPENRIG_UI_COLOR_TEXT, 0,
                                                      100, lv_obj_get_style_width(global_toggle[index], LV_PART_MAIN),
                                                      LV_TEXT_ALIGN_CENTER);
        lv_label_set_text(global_toggle_state[index], "-");
    }
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    {
        lv_obj_t* name;

        wifi_toggle = openrig_ui_box(global_page[0], 2 + (OPENRIG_UI_GLOBAL_TOGGLE_COUNT * 160), 218, 156, 148,
                                     OPENRIG_UI_COLOR_PANEL, 0);
        lv_obj_add_flag(wifi_toggle, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(wifi_toggle, openrig_ui_wifi_event, LV_EVENT_CLICKED, NULL);
        name = openrig_ui_label(wifi_toggle, &openrig_bold_18, OPENRIG_UI_COLOR_TEXT, 4, 16, 148, LV_TEXT_ALIGN_CENTER);
        openrig_ui_bind(name, TR_WIFI);
        wifi_toggle_state = openrig_ui_label(wifi_toggle, &openrig_bold_22, OPENRIG_UI_COLOR_TEXT, 0, 100, 156,
                                             LV_TEXT_ALIGN_CENTER);
        lv_label_set_text(wifi_toggle_state, "-");
    }
#endif

#if !CONFIG_TONEX_CONTROLLER_IK_STAGE
    // the IK firmware tells nothing about its tuner, and all its settings fit one page
    openrig_ui_bind_button(openrig_ui_button(global_page[0], 482, 0, 156, 103, &openrig_bold_18, "",
                                             openrig_ui_tuner_event, NULL, NULL), TR_TUNER);
    openrig_ui_bind_between(lv_obj_get_child(openrig_ui_button(global_page[0], 642, 0, 156, 103, &openrig_bold_18, "",
                                                               openrig_ui_page_event, &page_context[1], NULL), 0),
                            TR_MORE, "", "  " LV_SYMBOL_RIGHT);
#endif
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    openrig_ui_bind_button(openrig_ui_button(global_page[0], 482, 0, 316, 103, &openrig_bold_22, "",
                                             openrig_ui_buttons_open_event, NULL, NULL), TR_BUTTONS);
    openrig_ui_bind_button(openrig_ui_button(global_page[0], 482, 109, 316, 103, &openrig_bold_22, "",
                                             openrig_ui_language_open_event, NULL, NULL), TR_LANGUAGE);
#else
    openrig_ui_bind_button(openrig_ui_button(global_page[0], 482, 109, 156, 103, &openrig_bold_18, "",
                                             openrig_ui_buttons_open_event, NULL, NULL), TR_BUTTONS);
    openrig_ui_bind_button(openrig_ui_button(global_page[0], 642, 109, 156, 103, &openrig_bold_18, "",
                                             openrig_ui_language_open_event, NULL, NULL), TR_LANGUAGE);
#endif
    status_label = openrig_ui_label(global_page[0], &openrig_bold_18, OPENRIG_UI_COLOR_MUTED, 10, 386, 600,
                                    LV_TEXT_ALIGN_LEFT);

#if !CONFIG_TONEX_CONTROLLER_IK_STAGE
    for (uint8_t index = 0; index < OPENRIG_UI_CHOICE_COUNT; index++)
    {
        lv_coord_t x = 2 + ((index % 2) * 400);
        lv_coord_t y = (index / 2) * 106;
        lv_obj_t* card = openrig_ui_box(global_page[1], x, y, 396, 102, OPENRIG_UI_COLOR_PANEL, 0);

        openrig_ui_bind(openrig_ui_label(card, &openrig_bold_18, OPENRIG_UI_COLOR_MUTED, 70, 16, 256,
                                         LV_TEXT_ALIGN_CENTER), choice_def[index].text);
        choice_value_label[index] = openrig_ui_label(card, &openrig_bold_28, OPENRIG_UI_COLOR_TEXT, 70, 46, 256,
                                                     LV_TEXT_ALIGN_CENTER);
        lv_label_set_text(choice_value_label[index], "-");
        // low bit: direction
        choice_context[index][0] = (uint8_t)(index << 1);
        choice_context[index][1] = (uint8_t)((index << 1) | 1);
        openrig_ui_set_bg_color(openrig_ui_button(card, 0, 0, 68, 102, &openrig_bold_28, LV_SYMBOL_LEFT,
                                                  openrig_ui_choice_event, &choice_context[index][0], NULL),
                                OPENRIG_UI_COLOR_LINE);
        openrig_ui_set_bg_color(openrig_ui_button(card, 328, 0, 68, 102, &openrig_bold_28, LV_SYMBOL_RIGHT,
                                                  openrig_ui_choice_event, &choice_context[index][1], NULL),
                                OPENRIG_UI_COLOR_LINE);
    }
    openrig_ui_bind_between(lv_obj_get_child(openrig_ui_button(global_page[1], 402, 318, 396, 102, &openrig_bold_28, "",
                                                               openrig_ui_page_event, &page_context[0], NULL), 0),
                            TR_BACK, LV_SYMBOL_LEFT "  ", "");
#endif
}

static void openrig_ui_create_tone(lv_obj_t* screen)
{
    // index of Bypass in global_toggle_def
    static uint8_t bypass_context;

    tone_panel = openrig_ui_box(screen, 0, 0, 800, OPENRIG_UI_VIEW_HEIGHT, OPENRIG_UI_COLOR_BG, 0);
    tone_image = lv_img_create(tone_panel);
    lv_obj_add_flag(tone_image, LV_OBJ_FLAG_HIDDEN);
    tone_number_label = openrig_ui_label(tone_panel, &openrig_bold_44, OPENRIG_UI_COLOR_ACCENT, 170, 9, 64,
                                         LV_TEXT_ALIGN_CENTER);
    tone_name_label = openrig_ui_label(tone_panel, &openrig_bold_36, OPENRIG_UI_COLOR_TEXT, 240, 14, 396,
                                       LV_TEXT_ALIGN_LEFT);
    tone_bypass = openrig_ui_button(tone_panel, 642, 2, 156, 66, &openrig_bold_22, "-", openrig_ui_toggle_event,
                                    &bypass_context, &tone_bypass_label);

    for (uint8_t index = 0; index < OPENRIG_UI_TONE_KNOB_COUNT; index++)
    {
        openrig_ui_create_bar(&tone_bar[index], tone_panel, 2 + (index * (800 / OPENRIG_UI_TONE_KNOB_COUNT)), 74,
                              (800 / OPENRIG_UI_TONE_KNOB_COUNT) - 4, 348,
                              (OPENRIG_UI_TONE_KNOB_COUNT > 5) ? &openrig_bold_18 : &openrig_bold_28,
                              (OPENRIG_UI_TONE_KNOB_COUNT > 5) ? &openrig_bold_44 : &openrig_bold_52, (tone_knob_def[index].parameter == OPENRIG_PARAM_VOLUME) ?
                              OPENRIG_UI_COLOR_VOLUME : OPENRIG_UI_COLOR_ACCENT, OPENRIG_SLIDER_TONE, index);
        lv_label_set_text(tone_bar[index].name, tone_knob_def[index].name);
    }
}

static void openrig_ui_loop_tap_event(lv_event_t* event)
{
    const uint8_t* loop = lv_event_get_user_data(event);
    openrig_usb_looper(OPENRIG_LOOPER_TAP, *loop, 0);
}

static void openrig_ui_loop_clear_event(lv_event_t* event)
{
    const uint8_t* loop = lv_event_get_user_data(event);
    openrig_usb_looper(OPENRIG_LOOPER_CLEAR, *loop, 0);
}

static void openrig_ui_loop_stop_event(lv_event_t* event)
{
    (void)event;
    openrig_usb_looper(OPENRIG_LOOPER_STOP_ALL, 0, 0);
}

static void openrig_ui_create_looper(lv_obj_t* screen)
{
    looper_panel = openrig_ui_box(screen, 0, 0, 800, OPENRIG_UI_VIEW_HEIGHT, OPENRIG_UI_COLOR_BG, 0);

    for (uint8_t loop = 0; loop < OPENRIG_LOOP_COUNT; loop++)
    {
        lv_obj_t* card = openrig_ui_box(looper_panel, 2 + (loop * 267), 0, 262, 352, OPENRIG_UI_COLOR_BG, 0);
        lv_obj_t* clear;

        looper_card[loop] = card;
        looper_context[loop] = loop;
        looper_title[loop] = openrig_ui_label(card, &openrig_bold_28, OPENRIG_UI_COLOR_TEXT, 8, 6, 130,
                                              LV_TEXT_ALIGN_LEFT);
        looper_time_label[loop] = openrig_ui_label(card, &openrig_bold_22, OPENRIG_UI_COLOR_MUTED, 140, 10, 114,
                                                   LV_TEXT_ALIGN_RIGHT);
        looper_tap[loop] = openrig_ui_button(card, 0, 48, 262, 150, &openrig_bold_36, "", openrig_ui_loop_tap_event,
                                             &looper_context[loop], &looper_tap_label[loop]);
        looper_state_label[loop] = openrig_ui_label(looper_tap[loop], &openrig_bold_18, OPENRIG_UI_COLOR_MUTED, 0, 112,
                                                    262, LV_TEXT_ALIGN_CENTER);
        openrig_ui_create_bar(&looper_bar[loop], card, 0, 202, 129, 148, &openrig_bold_18, &openrig_bold_44,
                              OPENRIG_UI_COLOR_ACCENT, OPENRIG_SLIDER_LOOP, loop);
        openrig_ui_bind(looper_bar[loop].name, TR_LEVEL);

        // held, so that a loop is not lost to a stray touch
        clear = openrig_ui_button(card, 133, 202, 129, 148, &openrig_bold_22, "", openrig_ui_ignore_event,
                                  NULL, NULL);
        openrig_ui_bind_between(lv_obj_get_child(clear, 0), TR_HOLD_CLEAR, LV_SYMBOL_TRASH "\n", "");
        lv_obj_set_y(lv_obj_get_child(clear, 0), 32);
        lv_label_set_long_mode(lv_obj_get_child(clear, 0), LV_LABEL_LONG_WRAP);
        lv_obj_add_event_cb(clear, openrig_ui_loop_clear_event, LV_EVENT_LONG_PRESSED, &looper_context[loop]);
    }

    looper_memory_label = openrig_ui_label(looper_panel, &openrig_bold_22, OPENRIG_UI_COLOR_MUTED, 12, 374, 380,
                                           LV_TEXT_ALIGN_LEFT);
    looper_stop_all = openrig_ui_button(looper_panel, 402, 356, 396, 66, &openrig_bold_28, "",
                                        openrig_ui_loop_stop_event, NULL, NULL);
    openrig_ui_bind_between(lv_obj_get_child(looper_stop_all, 0), TR_STOP_ALL, LV_SYMBOL_STOP "  ", "");
    looper_message_label = openrig_ui_label(looper_panel, &openrig_bold_28, OPENRIG_UI_COLOR_MUTED, 0, 190, 800,
                                            LV_TEXT_ALIGN_CENTER);
}

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
static void openrig_ui_model_event(lv_event_t* event)
{
    const uint8_t* model = lv_event_get_user_data(event);

    openrig_usb_set_block_model(editor_block, *model);
}
#endif

static void openrig_ui_create_block_editor(lv_obj_t* screen)
{
    block_editor_panel = openrig_ui_box(screen, 0, 0, 800, OPENRIG_UI_VIEW_HEIGHT, OPENRIG_UI_COLOR_BG, 0);
    // touches must not reach the view below
    lv_obj_add_flag(block_editor_panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(block_editor_panel, LV_OBJ_FLAG_GESTURE_BUBBLE);
    block_editor_header = openrig_ui_box(block_editor_panel, 2, 2, 476, 66, OPENRIG_UI_COLOR_PANEL, 0);
    block_editor_icon = openrig_ui_icon(block_editor_header, openrig_icon_large[OPENRIG_ICON_UNKNOWN], 12, 9);
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    editor_image = openrig_ui_tile_image(block_editor_header);
#endif
    block_editor_title = openrig_ui_label(block_editor_header, &openrig_bold_28, OPENRIG_UI_COLOR_TEXT, 74, 16, 396,
                                          LV_TEXT_ALIGN_LEFT);
    openrig_ui_button(block_editor_panel, 482, 2, 156, 66, &openrig_bold_22, "-", openrig_ui_editor_state_event, NULL,
                      &block_editor_state);
    openrig_ui_bind_button(openrig_ui_button(block_editor_panel, 642, 2, 156, 66, &openrig_bold_22, "", openrig_ui_editor_back_event, NULL,
                      NULL), TR_BACK);

    for (uint8_t index = 0; index < OPENRIG_BLOCK_PARAMETER_COUNT; index++)
        openrig_ui_create_bar(&block_editor_bar[index], block_editor_panel, 2 + (index * 200), 74, 196, 348,
                              &openrig_bold_28, &openrig_bold_52, OPENRIG_UI_COLOR_ACCENT, OPENRIG_SLIDER_BLOCK, index);
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    for (uint8_t index = 0; index < OPENRIG_UI_MODEL_BUTTONS; index++)
    {
        model_context[index] = index;
        model_button[index] = openrig_ui_button(block_editor_panel, 2, 74, 100, 56, &openrig_bold_18, "",
                                                openrig_ui_model_event, &model_context[index], &model_caption[index]);
        lv_obj_add_flag(model_button[index], LV_OBJ_FLAG_HIDDEN);
    }
#endif
    lv_obj_add_flag(block_editor_panel, LV_OBJ_FLAG_HIDDEN);
}

// The pictures to choose from for a preset
static uint8_t openrig_ui_picker_count(void)
{
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    // the amps only: the pedals of the partition are the pictures of the effects
    return LV_MIN(openrig_skins_count(), 28);
#else
    return openrig_skins_count();
#endif
}

static void openrig_ui_show_picker_page(uint8_t page)
{
    uint8_t count = openrig_ui_picker_count();
    uint8_t current = openrig_settings_skin(picker_slot);

    picker_page = page;
    for (uint8_t card = 0; card < OPENRIG_UI_PICKER_CARDS; card++)
    {
        uint16_t index = (uint16_t)(page * OPENRIG_UI_PICKER_CARDS) + card;
        uint8_t picture = (index < count) && openrig_skin_load(&picker_skin[card], (uint8_t)index, 230, 88);

        openrig_ui_set_hidden(picker_card[card], !picture);
        if (!picture)
            continue;
        lv_img_set_src(picker_image[card], &picker_skin[card].image);
        lv_obj_center(picker_image[card]);
        openrig_ui_set_card_style(picker_card[card], index == current, 0);
        lv_obj_invalidate(picker_card[card]);
    }
    lv_label_set_text_fmt(picker_page_label, "%u / %u", (unsigned)page + 1,
                          (unsigned)(count + OPENRIG_UI_PICKER_CARDS - 1) / OPENRIG_UI_PICKER_CARDS);
}

static void openrig_ui_open_picker(uint8_t slot)
{
    uint8_t current = openrig_settings_skin(slot);

    picker_slot = slot;
    lv_label_set_text_fmt(picker_title, "%u  %s", (unsigned)slot + 1, shown.preset[slot].name);
    openrig_ui_show_picker_page((current < openrig_ui_picker_count()) ? (current / OPENRIG_UI_PICKER_CARDS) : 0);
    lv_obj_clear_flag(picker_panel, LV_OBJ_FLAG_HIDDEN);
}

static void openrig_ui_close_picker(void)
{
    lv_obj_add_flag(picker_panel, LV_OBJ_FLAG_HIDDEN);
    for (uint8_t card = 0; card < OPENRIG_UI_PICKER_CARDS; card++)
    {
        lv_img_set_src(picker_image[card], openrig_icon_large[OPENRIG_ICON_AMP]);
        openrig_skin_free(&picker_skin[card]);
    }
}

static void openrig_ui_picker_card_event(lv_event_t* event)
{
    const uint8_t* card = lv_event_get_user_data(event);

    openrig_settings_set_skin(picker_slot, (uint8_t)((picker_page * OPENRIG_UI_PICKER_CARDS) + *card));
    openrig_ui_close_picker();
}

static void openrig_ui_picker_none_event(lv_event_t* event)
{
    (void)event;
    openrig_settings_set_skin(picker_slot, OPENRIG_SKIN_NONE);
    openrig_ui_close_picker();
}

static void openrig_ui_picker_back_event(lv_event_t* event)
{
    (void)event;
    openrig_ui_close_picker();
}

static void openrig_ui_turn_picker(int8_t delta)
{
    uint8_t pages = (uint8_t)((openrig_ui_picker_count() + OPENRIG_UI_PICKER_CARDS - 1) / OPENRIG_UI_PICKER_CARDS);

    if (pages > 0)
        openrig_ui_show_picker_page((uint8_t)((picker_page + pages + delta) % pages));
}

static void openrig_ui_picker_page_event(lv_event_t* event)
{
    const int8_t* delta = lv_event_get_user_data(event);
    openrig_ui_turn_picker(*delta);
}

static void openrig_ui_picker_gesture(lv_event_t* event)
{
    lv_dir_t direction = lv_indev_get_gesture_dir(lv_indev_get_act());

    (void)event;
    if ((direction != LV_DIR_LEFT) && (direction != LV_DIR_RIGHT))
        return;
    // the card under the finger must not be chosen on release
    lv_indev_wait_release(lv_indev_get_act());
    openrig_ui_turn_picker((direction == LV_DIR_LEFT) ? 1 : -1);
}

static void openrig_ui_create_picker(lv_obj_t* screen)
{
    static uint8_t card_context[OPENRIG_UI_PICKER_CARDS];
    static int8_t turn_context[2] = { -1, 1 };

    picker_panel = openrig_ui_box(screen, 0, 0, 800, 480, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(picker_panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(picker_panel, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(picker_panel, openrig_ui_picker_gesture, LV_EVENT_GESTURE, NULL);
    picker_title = openrig_ui_label(picker_panel, &openrig_bold_36, OPENRIG_UI_COLOR_TEXT, 12, 10, 620,
                                    LV_TEXT_ALIGN_LEFT);
    openrig_ui_bind_button(openrig_ui_button(picker_panel, 642, 2, 156, 62, &openrig_bold_22, "", openrig_ui_picker_back_event, NULL,
                      NULL), TR_BACK);

    for (uint8_t card = 0; card < OPENRIG_UI_PICKER_CARDS; card++)
    {
        picker_card[card] = openrig_ui_box(picker_panel, 2 + ((card % 3) * 267), 70 + ((card / 3) * 113), 262, 108,
                                           OPENRIG_UI_COLOR_PANEL, 0);
        picker_image[card] = lv_img_create(picker_card[card]);
        card_context[card] = card;
        lv_obj_add_flag(picker_card[card], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(picker_card[card], openrig_ui_picker_card_event, LV_EVENT_CLICKED, &card_context[card]);
    }

    openrig_ui_button(picker_panel, 2, 412, 156, 66, &openrig_bold_28, LV_SYMBOL_LEFT,
                      openrig_ui_picker_page_event, &turn_context[0], NULL);
    openrig_ui_bind_button(openrig_ui_button(picker_panel, 162, 412, 200, 66, &openrig_bold_22, "",
                      openrig_ui_picker_none_event, NULL, NULL), TR_NO_PICTURE);
    picker_page_label = openrig_ui_label(picker_panel, &openrig_bold_28, OPENRIG_UI_COLOR_MUTED, 372, 428, 260,
                                         LV_TEXT_ALIGN_CENTER);
    openrig_ui_button(picker_panel, 642, 412, 156, 66, &openrig_bold_28, LV_SYMBOL_RIGHT,
                      openrig_ui_picker_page_event, &turn_context[1], NULL);
    lv_obj_add_flag(picker_panel, LV_OBJ_FLAG_HIDDEN);
}

static void openrig_ui_create_navigation(lv_obj_t* screen)
{
    for (uint8_t index = 0; index < OPENRIG_UI_VIEW_COUNT; index++)
    {
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
        // the IK firmware has no looper: its button exists, but not on the screen
        uint8_t place = (index > OPENRIG_VIEW_LOOPER) ? (index - 1) : index;
#else
        uint8_t place = index;
#endif

        nav_button[index] = openrig_ui_box(screen, place * OPENRIG_UI_NAV_WIDTH, OPENRIG_UI_NAV_Y, OPENRIG_UI_NAV_WIDTH,
                                           52, OPENRIG_UI_COLOR_BG, 0);
        lv_obj_add_flag(nav_button[index], LV_OBJ_FLAG_CLICKABLE);
        view_context[index] = (enum OpenRigView)index;
        lv_obj_add_event_cb(nav_button[index], openrig_ui_nav_event, LV_EVENT_CLICKED, &view_context[index]);
        nav_label[index] = openrig_ui_label(nav_button[index], &openrig_medium_16, OPENRIG_UI_COLOR_MUTED, 0, 16,
                                            OPENRIG_UI_NAV_WIDTH, LV_TEXT_ALIGN_CENTER);
        openrig_ui_bind(nav_label[index], view_name[index]);
        nav_line[index] = openrig_ui_box(nav_button[index], 24, 46, OPENRIG_UI_NAV_WIDTH - 48, 5,
                                         OPENRIG_UI_COLOR_ACCENT, 0);
        lv_obj_add_flag(nav_line[index], LV_OBJ_FLAG_HIDDEN);
    }
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    lv_obj_add_flag(nav_button[OPENRIG_VIEW_LOOPER], LV_OBJ_FLAG_HIDDEN);
#endif
}

static void openrig_ui_set_locked(uint8_t lock)
{
    uint32_t color = lock ? OPENRIG_UI_COLOR_BG : OPENRIG_UI_COLOR_MUTED;

    locked = lock;
    if (lock)
    {
        if (!lv_obj_has_flag(picker_panel, LV_OBJ_FLAG_HIDDEN))
            openrig_ui_close_picker();
        openrig_ui_show_view(OPENRIG_VIEW_STAGE);
    }
    openrig_ui_set_hidden(lock_shield, !lock);
    openrig_ui_set_bg_color(lock_button, lock ? OPENRIG_UI_COLOR_ACCENT : OPENRIG_UI_COLOR_BG);
    openrig_ui_set_bg_color(lock_body, color);
    lv_obj_set_style_border_color(lock_shackle, lv_color_hex(color), LV_PART_MAIN);
    // an open shackle stands to the side
    lv_obj_set_x(lock_shackle, lock ? 24 : 36);
    openrig_ui_raise_lock();
    if (!lock)
    {
        // back above the padlock, which they cover
        lv_obj_move_foreground(picker_panel);
        lv_obj_move_foreground(buttons_panel);
        lv_obj_move_foreground(actions_panel);
        lv_obj_move_foreground(language_panel);
        lv_obj_move_foreground(tuner_panel);
    }
}

// Held on purpose in both directions: neither a stray touch nor a sleeve changes the lock
static void openrig_ui_lock_event(lv_event_t* event)
{
    if (lv_event_get_code(event) == LV_EVENT_PRESSED)
    {
        lock_press_ms = openrig_ui_now_ms();
        lock_handled = 0;
    }
    else if (!lock_handled && ((openrig_ui_now_ms() - lock_press_ms) >= OPENRIG_UI_LOCK_HOLD_MS))
    {
        lock_handled = 1;
        openrig_ui_set_locked(!locked);
    }
}

static void openrig_ui_create_lock(lv_obj_t* screen)
{
    lv_obj_t* bar;

    // invisible, over everything: takes all touches except those on the padlock
    lock_shield = openrig_ui_box(screen, 0, 0, 800, 480, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(lock_shield, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_add_flag(lock_shield, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(lock_shield, LV_OBJ_FLAG_GESTURE_BUBBLE);
    bar = openrig_ui_box(lock_shield, 0, OPENRIG_UI_NAV_Y, 732, 52, OPENRIG_UI_COLOR_BG, 0);
    lock_text = openrig_ui_label(bar, &openrig_bold_18, OPENRIG_UI_COLOR_MUTED, 0, 14, 720, LV_TEXT_ALIGN_RIGHT);
    openrig_ui_bind(lock_text, TR_LOCKED);

    lock_button = openrig_ui_box(screen, 732, OPENRIG_UI_NAV_Y, 68, 52, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(lock_button, LV_OBJ_FLAG_CLICKABLE);
    lock_shackle = openrig_ui_box(lock_button, 24, 9, 20, 24, OPENRIG_UI_COLOR_BG, 10);
    lv_obj_set_style_bg_opa(lock_shackle, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(lock_shackle, 4, LV_PART_MAIN);
    lock_body = openrig_ui_box(lock_button, 19, 23, 30, 20, OPENRIG_UI_COLOR_MUTED, 3);
    lv_obj_add_event_cb(lock_button, openrig_ui_lock_event, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(lock_button, openrig_ui_lock_event, LV_EVENT_LONG_PRESSED_REPEAT, NULL);
}

static void openrig_ui_raise_lock(void)
{
    if (locked)
    {
        lv_obj_move_foreground(lock_shield);
        lv_obj_move_foreground(lock_button);
    }
}

void openrig_ui_init(void)
{
    lv_obj_t* screen = lv_obj_create(NULL);

    openrig_skins_init();
    openrig_diag_init();

    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, lv_color_hex(OPENRIG_UI_COLOR_BG), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);

    openrig_ui_create_stage(screen);
    openrig_ui_create_presets(screen);
    openrig_ui_create_blocks(screen);
    openrig_ui_create_tone(screen);
    openrig_ui_create_looper(screen);
    openrig_ui_create_global(screen);
    openrig_ui_create_block_editor(screen);
    clip_badge = openrig_ui_badge(screen, 0, 0, 160, "");
    openrig_ui_create_navigation(screen);
    openrig_ui_create_lock(screen);
    openrig_ui_create_picker(screen);
    openrig_ui_create_buttons(screen);
    openrig_ui_create_language(screen);
    openrig_ui_create_tuner(screen);
    openrig_ui_set_locked(0);

    lv_scr_load(screen);
    memset(&shown, 0, sizeof(shown));
    shown_valid = 0;
    current_view = 0xFF;
    openrig_ui_show_view(OPENRIG_VIEW_STAGE);
    initialized = 1;
}

static void openrig_ui_status_text(const OpenRigStatus* status, char* text, size_t size)
{
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    if (status->connected)
    {
        snprintf(text, size, "%s", (status->hello_status == OPENRIG_HELLO_OK) ? "ToneX One" : openrig_tr(TR_CONNECTING));
        return;
    }
#endif
    if (!status->connected)
        snprintf(text, size, "%s", openrig_tr(TR_WAITING));
    else if (status->hello_status == OPENRIG_HELLO_OK)
        snprintf(text, size, "OpenRig %u.%u.%u", status->firmware_major,
                 status->firmware_minor, status->firmware_patch);
    else if (status->hello_status == OPENRIG_HELLO_INCOMPATIBLE)
        snprintf(text, size, "%s", openrig_tr(TR_INCOMPATIBLE));
    else if (status->hello_status == OPENRIG_HELLO_TIMEOUT)
        snprintf(text, size, "%s", openrig_tr(TR_NO_REPLY));
    else
        snprintf(text, size, "%s", openrig_tr(TR_CONNECTING));
}

// Chooses the blocks for Stage: those that are on and, up to eight, the most wanted of the others.
// A block keeps its place when it is switched off, so the tiles do not jump.
static uint16_t openrig_ui_stage_blocks(const OpenRigStatus* status)
{
    static uint16_t chosen;
    static uint8_t chosen_slot = OPENRIG_UI_NOTHING_SHOWN;
    static uint8_t chosen_category[OPENRIG_BLOCK_COUNT];
    uint8_t changed = chosen_slot != status->active_slot;
    uint8_t count = 0;

    for (uint8_t id = 0; id < OPENRIG_BLOCK_COUNT; id++)
    {
        changed |= chosen_category[id] != status->block[id].category;
        chosen_category[id] = status->block[id].category;
    }
    if (changed)
        chosen = 0;
    chosen_slot = status->active_slot;

    for (uint8_t id = 0; id < OPENRIG_BLOCK_COUNT; id++)
    {
        if (status->block[id].flags & 1U)
            chosen |= (uint16_t)(1U << id);
        count += (chosen >> id) & 1U;
    }
    for (uint8_t wanted = 0; wanted < sizeof(stage_priority); wanted++)
    {
        for (uint8_t index = 0; (index < OPENRIG_BLOCK_COUNT) && (count < OPENRIG_UI_CHAIN_LARGE_MAX); index++)
        {
            uint8_t id = status->chain_order[index];

            if ((status->block[id].category == stage_priority[wanted]) && !((chosen >> id) & 1U))
            {
                chosen |= (uint16_t)(1U << id);
                count++;
            }
        }
    }
    return chosen;
}

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
// The colours of the effects, as on the 1.69
static uint32_t openrig_ui_effect_color(uint8_t category)
{
    switch (category)
    {
        case 1: return 0x9AA5B1;
        case 2: return 0x2EC4B6;
        case 4: return 0xC9B458;
        case 6: return 0xB46CFF;
        case 9: return 0x2FA8FF;
        case 10: return 0x5B7CFF;
        case 32: return OPENRIG_UI_COLOR_ACCENT;
        case 33: return 0xC08A5B;
        default: return OPENRIG_UI_COLOR_LINE;
    }
}

// What plays, short enough for the tile: "Plate", "Spring 2", "Tape", "VIR Cab"
static const char* openrig_ui_short_model(const OpenRigBlock* block)
{
    const OpenRigCatalogModel* model = openrig_catalog_find_model(block->category, block->model);

    switch (block->category)
    {
        case 1: return "Gate";
        case 2: return "Comp";
        case 4: return "EQ";
        case 32: return "Amp";
        case 33: return (block->model == 1) ? "VIR Cab" : ((block->model == 2) ? "No Cab" : "Cab");
        case 9: return (block->model == 1) ? "Tape" : "Digital";
        default: return (model != NULL) ? model->name : openrig_catalog_category_name(block->category);
    }
}

// All eight blocks of the IK firmware, in the order of the signal, as pictures
static void openrig_ui_refresh_chain(const OpenRigStatus* status, uint8_t ready)
{
    uint8_t place = 0;
    uint8_t new_amp = chain_slot != status->active_slot;
    uint8_t count = 0;

    for (uint8_t index = 0; index < OPENRIG_BLOCK_COUNT; index++)
        count += status->block[status->chain_order[index]].category != 0;
    openrig_ui_set_hidden(chain_panel, !ready || !status->blocks_known || (count == 0));
    if (!ready || !status->blocks_known || (count == 0))
        return;

    for (uint8_t index = 0; index < OPENRIG_BLOCK_COUNT; index++)
    {
        uint8_t id = status->chain_order[index];
        const OpenRigBlock* block = &status->block[id];
        OpenRigTile* tile = &chain_tile[place];
        uint8_t on = block->flags & 1U;
        uint8_t moved;

        if (block->category == 0)
            continue;
        moved = tile->id != id;
        if (moved || (tile->category != block->category) || (tile->on != on) || (tile->model != block->model) ||
            (new_amp && (block->category == 32)))
        {
            lv_obj_set_x(chain_chip[place], ((800 - (count * 98)) / 2) + (place * 98) + 1);
            openrig_ui_show_pedal(chain_image[place], chain_cab[place], &chain_skin[place], block->category,
                                  status->active_slot, OPENRIG_UI_TILE_WIDTH - 10, OPENRIG_UI_TILE_HEIGHT - 10);
            openrig_ui_set_text_if_changed(chain_label[place], openrig_ui_short_model(block));
            openrig_ui_style_tile(chain_icon[place], chain_image[place], chain_cab[place], chain_label[place], on);
            // a lit effect has a frame in its colour
            if (on)
                lv_obj_set_style_border_color(chain_icon[place], lv_color_hex(openrig_ui_effect_color(block->category)),
                                              LV_PART_MAIN);
            tile->id = id;
            tile->category = block->category;
            tile->on = on;
            tile->model = block->model;
            openrig_ui_set_hidden(chain_chip[place], 0);
        }
        place++;
    }
    chain_slot = status->active_slot;
    for (; place < OPENRIG_BLOCK_COUNT; place++)
    {
        chain_tile[place].id = OPENRIG_UI_NOTHING_SHOWN;
        openrig_ui_set_hidden(chain_chip[place], 1);
    }
    chain_count = count;
}
#else
static void openrig_ui_refresh_chain(const OpenRigStatus* status, uint8_t ready)
{
    uint16_t chosen;
    uint8_t count = 0;
    uint8_t place = 0;
    uint8_t moved;
    uint8_t large;
    lv_coord_t step;

    openrig_ui_set_hidden(chain_panel, !ready || (chain_count == 0));
    if (!ready)
        chain_count = 0;
    // the old tiles stay while the next preset loads
    if (!ready || !status->blocks_known)
        return;

    chosen = openrig_ui_stage_blocks(status);
    for (uint8_t id = 0; id < OPENRIG_BLOCK_COUNT; id++)
        count += (chosen >> id) & 1U;
    if (count == 0)
        return;

    moved = count != chain_count;
    chain_count = count;
    large = count <= OPENRIG_UI_CHAIN_LARGE_MAX;
    step = 800 / count;

    for (uint8_t index = 0; index < OPENRIG_BLOCK_COUNT; index++)
    {
        uint8_t id = status->chain_order[index];
        const OpenRigBlock* block = &status->block[id];
        OpenRigTile* tile = &chain_tile[place];
        const OpenRigCategoryStyle* style;
        uint8_t on = block->flags & 1U;

        if (!((chosen >> id) & 1U))
            continue;
        if (moved)
        {
            lv_coord_t width = step - (large ? 6 : 4);

            lv_obj_set_pos(chain_chip[place], (place * step) + (large ? 3 : 2) + ((800 - (count * step)) / 2), 0);
            lv_obj_set_width(chain_chip[place], width);
            lv_obj_set_pos(chain_icon[place], (width - (large ? 48 : 32)) / 2, large ? 12 : 22);
            lv_obj_set_width(chain_label[place], width);
            lv_obj_set_y(chain_label[place], large ? 72 : 74);
            lv_obj_set_style_text_font(chain_label[place], large ? &openrig_bold_22 :
                                       ((count <= OPENRIG_UI_CHAIN_MEDIUM_MAX) ? &openrig_bold_18 :
                                        &lv_font_montserrat_14), LV_PART_MAIN);
            openrig_ui_set_hidden(chain_chip[place], 0);
        }
        if (moved || (tile->id != id) || (tile->category != block->category) || (tile->on != on))
        {
            style = openrig_ui_category(block->category);
            tile->id = id;
            tile->category = block->category;
            tile->on = on;
            lv_img_set_src(chain_icon[place], large ? openrig_icon_large[style->icon] : openrig_icon_small[style->icon]);
            openrig_ui_set_text_if_changed(chain_label[place], style->short_name);
            openrig_ui_style_block(chain_chip[place], chain_icon[place], style, on);
        }
        place++;
    }
    for (; place < OPENRIG_BLOCK_COUNT; place++)
    {
        chain_tile[place].id = OPENRIG_UI_NOTHING_SHOWN;
        openrig_ui_set_hidden(chain_chip[place], 1);
    }
    openrig_ui_set_hidden(chain_panel, 0);
}
#endif

// "1.0.0" of "openrig-ws43b-1.0.0"
static const char* openrig_ui_version(void)
{
    const char* version = esp_app_get_description()->version;
    const char* number = strrchr(version, '-');

    return (number != NULL) ? (number + 1) : version;
}

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
static void openrig_ui_slide_x(void* object, int32_t value)
{
    lv_obj_set_style_translate_x((lv_obj_t*)object, (lv_coord_t)value, LV_PART_MAIN);
}

static void openrig_ui_flash_color(void* object, int32_t value)
{
    // from a bright orange back to the orange of the number
    lv_color_t color = lv_color_mix(lv_color_hex(OPENRIG_UI_COLOR_ACCENT), lv_color_hex(0xFFB36B), (uint8_t)value);

    lv_obj_set_style_text_color((lv_obj_t*)object, color, LV_PART_MAIN);
}

// A preset change: the number and the name come in from the side of the change, the number lights up.
// Only a translation and a colour: nothing is drawn into a layer of its own.
static void openrig_ui_slide_preset(uint8_t slot)
{
    // one after another: the number, the name, then the line under it
    lv_obj_t* targets[] = { preset_number_label, preset_name_label, amp_name_label };
    static const uint16_t delays[] = { 0, 35, 70 };
    static const int8_t shares[] = { 4, 4, 2 };
    uint8_t steps;
    int32_t from;
    lv_anim_t anim;

    if (slide_slot == slot)
        return;
    if (slide_slot >= OPENRIG_PRESET_COUNT)
    {
        slide_slot = slot;
        return;
    }
    steps = (uint8_t)((slot + OPENRIG_PRESET_COUNT - slide_slot) % OPENRIG_PRESET_COUNT);
    from = (steps <= (OPENRIG_PRESET_COUNT / 2)) ? OPENRIG_UI_SLIDE_PX : -OPENRIG_UI_SLIDE_PX;
    slide_slot = slot;

    for (uint8_t index = 0; index < 3; index++)
    {
        lv_anim_del(targets[index], openrig_ui_slide_x);
        lv_anim_init(&anim);
        lv_anim_set_var(&anim, targets[index]);
        lv_anim_set_exec_cb(&anim, openrig_ui_slide_x);
        lv_anim_set_values(&anim, (from * shares[index]) / 4, 0);
        lv_anim_set_time(&anim, OPENRIG_UI_SLIDE_MS);
        lv_anim_set_delay(&anim, delays[index]);
        lv_anim_set_early_apply(&anim, true);
        // a touch past the place and back: it lands instead of stopping
        lv_anim_set_path_cb(&anim, lv_anim_path_overshoot);
        lv_anim_start(&anim);
    }
    lv_anim_del(preset_number_label, openrig_ui_flash_color);
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, preset_number_label);
    lv_anim_set_exec_cb(&anim, openrig_ui_flash_color);
    lv_anim_set_values(&anim, 0, 255);
    lv_anim_set_time(&anim, OPENRIG_UI_FLASH_MS);
    // bright for a moment, then back to orange
    lv_anim_set_path_cb(&anim, lv_anim_path_ease_in);
    lv_anim_start(&anim);
}

// The tempo of the pedal, and a dot that lights on every beat
static void openrig_ui_refresh_beat(const OpenRigStatus* status, uint8_t ready)
{
    uint8_t known = ready && status->parameters_known && status->parameter_valid[TONEX_LINK_PARAM_BPM];
    uint32_t now = lv_tick_get();
    uint32_t bpm;
    uint8_t lit;

    openrig_ui_set_hidden(bpm_label, !known);
    openrig_ui_set_hidden(beat_dot, !known);
    if (!known)
        return;
    bpm = 40 + ((((uint32_t)status->parameters[TONEX_LINK_PARAM_BPM]) * 200 + 63) / 127);
    if (status->parameters[TONEX_LINK_PARAM_BPM] != beat_bpm)
    {
        char text[16];

        beat_bpm = status->parameters[TONEX_LINK_PARAM_BPM];
        beat_start_ms = now;
        snprintf(text, sizeof(text), "%u BPM", (unsigned)bpm);
        lv_label_set_text(bpm_label, text);
        lv_obj_set_x(beat_dot, OPENRIG_UI_TEXT_X + 2 + lv_txt_get_width(text, strlen(text), &openrig_medium_16, 0, LV_TEXT_FLAG_NONE) + 8);
    }
    lit = ((now - beat_start_ms) % (60000 / bpm)) < 90;
    if (lit != beat_lit)
    {
        beat_lit = lit;
        lv_obj_set_style_bg_color(beat_dot, lv_color_hex(lit ? OPENRIG_UI_COLOR_ACCENT : OPENRIG_UI_COLOR_LINE),
                                  LV_PART_MAIN);
    }
}
#endif

static void openrig_ui_refresh_stage(const OpenRigStatus* status, uint8_t ready)
{
    static const lv_font_t* const fonts[] = { &openrig_font_name, &openrig_bold_62, &openrig_bold_44 };
    static char shown_name[160] = "?";
    char text[64];
    char name[160];

    openrig_ui_status_text(status, text, sizeof(text));
    snprintf(name, sizeof(name), "%s %s   |   %s", "Controller", openrig_ui_version(), text);
    if (strcmp(lv_label_get_text(status_label), name) != 0)
    {
        lv_label_set_text(status_label, name);
        openrig_ui_set_text_color(status_label, ready ? OPENRIG_UI_COLOR_IN_TUNE : OPENRIG_UI_COLOR_MUTED);
    }

    // the state of the connection takes the place of the name
    if (!ready)
        snprintf(name, sizeof(name), "%s", text);
    else
        snprintf(name, sizeof(name), "%s", status->preset_name[0] ? status->preset_name :
                                           (status->presets_known ? openrig_tr(TR_UNNAMED) : ""));
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    snprintf(text, sizeof(text), "%02u", (unsigned)status->active_slot + 1);
    openrig_ui_set_text_if_changed(preset_number_label, ready ? text : "--");
    if (strcmp(name, shown_name) != 0)
    {
        // two lines beside the number, in the largest font that shows all of it
        static const lv_font_t* const line_fonts[] = { &openrig_bold_36, &openrig_bold_28, &openrig_bold_22 };
        lv_coord_t height;

        strcpy(shown_name, name);
        openrig_ui_fit_text(preset_name_label, name, OPENRIG_UI_NAME_W, 84, line_fonts, 3, &height);
        lv_obj_set_height(preset_name_label, height);
        lv_label_set_text(preset_name_label, name);
    }
    if (ready)
        openrig_ui_slide_preset(status->active_slot);
    openrig_ui_refresh_beat(status, ready);
    (void)fonts;
#else
    snprintf(text, sizeof(text), "%u", (unsigned)status->active_slot + 1);
    openrig_ui_set_text_if_changed(preset_number_label, ready ? text : "-");

    if (strcmp(name, shown_name) != 0)
    {
        lv_coord_t height;

        strcpy(shown_name, name);
        openrig_ui_fit_text(preset_name_label, name, OPENRIG_UI_NAME_WIDTH, OPENRIG_UI_NAME_HEIGHT, fonts, 3, &height);
        lv_obj_set_height(preset_name_label, height);
        lv_obj_set_y(preset_name_label, 2 + ((OPENRIG_UI_NAME_HEIGHT - height) / 2));
        lv_label_set_text(preset_name_label, name);
    }
#endif

    // the values of the last preset stay until the new ones come
    openrig_ui_set_hidden(meter_panel, !ready);
    for (uint8_t index = 0; (index < OPENRIG_UI_STAGE_KNOBS) && ready && status->parameters_known; index++)
    {
        uint8_t value = status->parameters[tone_knob_def[index].parameter];

        if (meter_shown[index] == value)
            continue;
        meter_shown[index] = value;
        lv_obj_set_width(meter_fill[index], (OPENRIG_UI_METER_WIDTH * value) / 127);
        lv_label_set_text_fmt(meter_value[index], "%u", openrig_ui_percent(value));
    }

    openrig_ui_refresh_edit(status, ready);
    openrig_ui_refresh_chain(status, ready);
}

static void openrig_ui_refresh_clip(const OpenRigStatus* status)
{
    if (status->clip_in || status->clip_out)
        openrig_ui_set_text_if_changed(lv_obj_get_child(clip_badge, 0), (status->clip_in && status->clip_out) ?
                                       openrig_tr(TR_CLIP_BOTH) : (status->clip_in ? openrig_tr(TR_CLIP_IN) : openrig_tr(TR_CLIP_OUT)));
    openrig_ui_set_hidden(clip_badge, !(status->clip_in || status->clip_out));
}

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
// A copy per preset of the large picture took 20 x 140 KB and the memory ran out. The pictures are kept
// by their number instead: the large one for the preset shown and its two neighbours, the small ones
// once for every picture in use.
#define OPENRIG_UI_LARGE_POOL       3
#define OPENRIG_UI_SMALL_POOL       64
static OpenRigSkin large_pool[OPENRIG_UI_LARGE_POOL];
static uint32_t large_used[OPENRIG_UI_LARGE_POOL];
static uint32_t large_clock;
static uint8_t large_shown = OPENRIG_SKIN_NONE;
static OpenRigSkin small_pool[OPENRIG_UI_SMALL_POOL];
static OpenRigSkin no_skin;

static OpenRigSkin* openrig_ui_large(uint8_t slot)
{
    uint8_t picture = openrig_settings_skin(slot);
    uint8_t victim = 0;

    for (uint8_t index = 0; index < OPENRIG_UI_LARGE_POOL; index++)
    {
        if (large_pool[index].valid && (large_pool[index].index == picture))
        {
            large_used[index] = ++large_clock;
            return &large_pool[index];
        }
    }
    // the oldest one, never the picture on the screen
    victim = OPENRIG_UI_LARGE_POOL;
    for (uint8_t index = 0; index < OPENRIG_UI_LARGE_POOL; index++)
    {
        if (large_pool[index].valid && (large_pool[index].index == large_shown))
            continue;
        if ((victim == OPENRIG_UI_LARGE_POOL) || (large_used[index] < large_used[victim]))
            victim = index;
    }
    large_used[victim] = ++large_clock;
    return &large_pool[victim];
}

static OpenRigSkin* openrig_ui_small(uint8_t slot)
{
    uint8_t picture = openrig_settings_skin(slot);

    return (picture < OPENRIG_UI_SMALL_POOL) ? &small_pool[picture] : &no_skin;
}
#define OPENRIG_UI_LARGE_SKIN(slot)     openrig_ui_large(slot)
#define OPENRIG_UI_SMALL_SKIN(slot)     openrig_ui_small(slot)
#else
#define OPENRIG_UI_LARGE_SKIN(slot)     (&large_skin[slot])
#define OPENRIG_UI_SMALL_SKIN(slot)     (&small_skin[slot])
#endif

static uint8_t openrig_ui_load_large(uint8_t slot)
{
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    return openrig_skin_load(openrig_ui_large(slot), openrig_settings_skin(slot), OPENRIG_UI_AMP_W, OPENRIG_UI_AMP_H - 4);
#else
    return openrig_skin_load(&large_skin[slot], openrig_settings_skin(slot), 252, 94);
#endif
}

static uint8_t openrig_ui_load_small(uint8_t slot)
{
    return openrig_skin_load(OPENRIG_UI_SMALL_SKIN(slot), openrig_settings_skin(slot), 156, 64);
}

// Scaling takes a few milliseconds, so it is done ahead: one picture at a time while no finger is on
// the screen. Changing the preset then only has to draw.
static void openrig_ui_prepare_skins(const OpenRigStatus* status)
{
    if (!status->presets_known || (lv_disp_get_inactive_time(NULL) < 500))
        return;

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    // the neighbours of the preset shown, which a footswitch or a swipe brings next
    for (int8_t step = -1; step <= 1; step += 2)
    {
        uint8_t slot = (uint8_t)((status->active_slot + OPENRIG_PRESET_COUNT + step) % OPENRIG_PRESET_COUNT);
        uint8_t skin = openrig_settings_skin(slot);
        OpenRigSkin* large;

        if (skin >= openrig_skins_count())
            continue;
        large = openrig_ui_large(slot);
        if ((!large->valid || (large->index != skin)) && openrig_ui_load_large(slot))
            return;
    }
    for (uint8_t slot = 0; slot < OPENRIG_PRESET_COUNT; slot++)
    {
        uint8_t skin = openrig_settings_skin(slot);
        OpenRigSkin* small = openrig_ui_small(slot);

        if ((skin < openrig_skins_count()) && (!small->valid || (small->index != skin)) && openrig_ui_load_small(slot))
            return;
    }
#else
    for (uint8_t slot = 0; slot < OPENRIG_PRESET_COUNT; slot++)
    {
        uint8_t skin = openrig_settings_skin(slot);

        if (!(status->preset[slot].flags & 1U) || (skin >= openrig_skins_count()))
            continue;
        if (!large_skin[slot].valid || (large_skin[slot].index != skin))
        {
            if (openrig_ui_load_large(slot))
                return;
        }
        else if (!small_skin[slot].valid || (small_skin[slot].index != skin))
        {
            if (openrig_ui_load_small(slot))
                return;
        }
    }
#endif
}

static void openrig_ui_refresh_skins(const OpenRigStatus* status, uint8_t ready)
{
    static uint8_t shown_slot = OPENRIG_UI_NOTHING_SHOWN;
    static uint8_t shown_skin = OPENRIG_UI_SKIN_NOT_SHOWN;
    uint8_t slot = status->active_slot % OPENRIG_PRESET_COUNT;
    uint8_t skin = ready ? openrig_settings_skin(slot) : OPENRIG_SKIN_NONE;
    const lv_img_dsc_t* image;
    uint8_t picture;

    if (ready)
        openrig_ui_prepare_skins(status);
#if !CONFIG_TONEX_CONTROLLER_IK_STAGE
    openrig_ui_set_text_color(skin_hint_label, ready ? OPENRIG_UI_COLOR_BG : OPENRIG_UI_COLOR_ACCENT);
#endif
    if ((skin == shown_skin) && ((slot == shown_slot) || (skin == OPENRIG_SKIN_NONE)))
        return;
    shown_slot = slot;
    shown_skin = skin;
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    chain_slot = 0xFF;
#endif

    picture = ready && openrig_ui_load_large(slot);
    image = &OPENRIG_UI_LARGE_SKIN(slot)->image;
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    large_shown = picture ? skin : OPENRIG_SKIN_NONE;
#endif
    lv_img_set_src(skin_image, picture ? image : openrig_icon_large[OPENRIG_ICON_AMP]);
    lv_obj_set_style_img_recolor_opa(skin_image, picture ? LV_OPA_TRANSP : LV_OPA_COVER, LV_PART_MAIN);
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    lv_obj_align(skin_image, LV_ALIGN_TOP_MID, 0, picture ? ((OPENRIG_UI_AMP_H - image->header.h) / 2) : 24);
#else
    lv_obj_align(skin_image, LV_ALIGN_TOP_MID, 0, picture ? (196 + ((94 - image->header.h) / 2)) : 204);
#endif
    openrig_ui_set_hidden(skin_hint_label, picture);

    picture = ready && openrig_ui_load_small(slot);
    if (picture)
    {
        image = &OPENRIG_UI_SMALL_SKIN(slot)->image;
        lv_img_set_src(tone_image, image);
        lv_obj_set_pos(tone_image, 8 + ((156 - image->header.w) / 2), 3 + ((64 - image->header.h) / 2));
    }
    openrig_ui_set_hidden(tone_image, !picture);
    lv_obj_set_x(tone_number_label, picture ? 170 : 8);
    lv_obj_set_x(tone_name_label, picture ? 240 : 80);
    lv_obj_set_width(tone_name_label, picture ? 396 : 556);
}

static void openrig_ui_refresh_presets(const OpenRigStatus* status, uint8_t ready)
{
    static const lv_font_t* const fonts[] = { &openrig_bold_36, &openrig_bold_28, &openrig_bold_22 };
    uint8_t known = ready && status->presets_known;
    uint8_t slots[OPENRIG_PRESET_COUNT];
    uint8_t count = 0;
    uint8_t active_page = 0;
    uint8_t pages;

    if (current_view != OPENRIG_VIEW_PRESETS)
        return;

    for (uint8_t slot = 0; (slot < OPENRIG_PRESET_COUNT) && known; slot++)
    {
        if (!(status->preset[slot].flags & 1U))
            continue;
        if (slot == status->active_slot)
            active_page = count / OPENRIG_UI_PRESET_TILES;
        slots[count++] = slot;
    }
    openrig_ui_set_text_if_changed(preset_message_label, !ready ? openrig_tr(TR_WAITING) :
                                   (!known ? openrig_tr(TR_LOADING_PRESETS) : ((count == 0) ? openrig_tr(TR_NO_PRESETS) : "")));

    pages = (count + OPENRIG_UI_PRESET_TILES - 1) / OPENRIG_UI_PRESET_TILES;
    if (pages != preset_pages)
    {
        preset_pages = pages;
        for (uint8_t page = 0; page < OPENRIG_UI_PRESET_PAGES; page++)
        {
            lv_obj_set_x(preset_dot[page], 400 - ((pages * 50) / 2) + 5 + (page * 50));
            openrig_ui_set_hidden(preset_dot[page], (pages < 2) || (page >= pages));
        }
    }
    // follows the preset that plays, until a swipe looks for another one
    if (status->active_slot != preset_followed)
    {
        openrig_ui_show_preset_page(active_page);
        preset_followed = status->active_slot;
    }
    if (preset_page >= pages)
        openrig_ui_show_preset_page(0);

    for (uint8_t tile = 0; tile < OPENRIG_UI_PRESET_TILES; tile++)
    {
        uint8_t place = (uint8_t)((preset_page * OPENRIG_UI_PRESET_TILES) + tile);
        uint8_t slot = (place < count) ? slots[place] : OPENRIG_UI_NOTHING_SHOWN;
        uint8_t active = slot == status->active_slot;
        uint8_t changed = slot != preset_tile_slot[tile];
        const char* name;
        uint8_t skin;

        openrig_ui_set_hidden(preset_card[tile], slot == OPENRIG_UI_NOTHING_SHOWN);
        preset_tile_slot[tile] = slot;
        if (slot == OPENRIG_UI_NOTHING_SHOWN)
            continue;

        if (changed)
            lv_label_set_text_fmt(preset_number[tile], "%u", (unsigned)slot + 1);
        if (changed || (active != preset_tile_active[tile]))
        {
            preset_tile_active[tile] = active;
            openrig_ui_set_card_style(preset_card[tile], active, 0);
            openrig_ui_set_text_color(preset_number[tile], active ? OPENRIG_UI_COLOR_BG : OPENRIG_UI_COLOR_ACCENT);
        }

        name = status->preset[slot].name[0] ? status->preset[slot].name : openrig_tr(TR_UNNAMED);
        if (strcmp(name, preset_tile_text[tile]) != 0)
        {
            snprintf(preset_tile_text[tile], sizeof(preset_tile_text[tile]), "%s", name);
            openrig_ui_fit_text(preset_tile_name[tile], name, 242, 92, fonts, 3, NULL);
            lv_label_set_text(preset_tile_name[tile], name);
        }

        skin = openrig_settings_skin(slot);
        if (changed || (skin != preset_tile_skin[tile]))
        {
            uint8_t picture = openrig_ui_load_small(slot);
            const lv_img_dsc_t* image = &OPENRIG_UI_SMALL_SKIN(slot)->image;

            preset_tile_skin[tile] = skin;
            if (picture)
            {
                lv_img_set_src(preset_image[tile], image);
                lv_obj_set_pos(preset_image[tile], 252 - image->header.w, 12 + ((64 - image->header.h) / 2));
            }
            openrig_ui_set_hidden(preset_image[tile], !picture);
        }
    }
}

static void openrig_ui_refresh_blocks(const OpenRigStatus* status, uint8_t ready)
{
    if (current_view != OPENRIG_VIEW_BLOCKS)
        return;

    if (!ready)
    {
        for (uint8_t index = 0; index < OPENRIG_BLOCK_COUNT; index++)
        {
            block_tile[index].id = OPENRIG_UI_NOTHING_SHOWN;
            openrig_ui_set_hidden(block_card[index], 1);
        }
    }
    openrig_ui_set_text_if_changed(block_loading_label, !ready ? openrig_tr(TR_WAITING) :
                                   ((block_tile[0].id == OPENRIG_UI_NOTHING_SHOWN) ? openrig_tr(TR_LOADING_BLOCKS) : ""));
    openrig_ui_set_hidden(block_hint_label, !ready);
    // the old cards stay while the next preset loads
    if (!ready || !status->blocks_known)
        return;

    for (uint8_t index = 0; index < OPENRIG_BLOCK_COUNT; index++)
    {
        uint8_t id = status->chain_order[index];
        const OpenRigBlock* block = &status->block[id];
        const OpenRigCategoryStyle* style = openrig_ui_category(block->category);
        OpenRigTile* tile = &block_tile[index];
        uint8_t on = block->flags & 1U;

        if ((tile->id == id) && (tile->category == block->category) && (tile->model == block->model) && (tile->on == on))
            continue;
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
        if (block->category == 0)
        {
            tile->id = id;
            tile->category = 0;
            openrig_ui_set_hidden(block_card[index], 1);
            continue;
        }
#endif

        if ((tile->id != id) || (tile->category != block->category) || (tile->model != block->model))
        {
            const OpenRigCatalogModel* model = openrig_catalog_find_model(block->category, block->model);
            char text[32];

            if (model != NULL)
                snprintf(text, sizeof(text), "%s", model->name);
            else
                snprintf(text, sizeof(text), "Model %u", block->model);
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
            openrig_ui_show_pedal(block_image[index], block_cab[index], &block_skin[index], block->category,
                                  status->active_slot, 176, 100);
            openrig_ui_set_wrapped_text(block_model_label[index], &openrig_medium_16, 188, text);
#else
            lv_img_set_src(block_icon[index], openrig_icon_large[style->icon]);
            openrig_ui_set_wrapped_text(block_model_label[index], &openrig_medium_16, OPENRIG_UI_BLOCK_NAME_WIDTH,
                                        text);
#endif
            lv_label_set_text(block_category_label[index], style->short_name);
        }
        tile->id = id;
        tile->category = block->category;
        tile->model = block->model;
        tile->on = on;
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
        openrig_ui_style_tile(block_card[index], block_image[index], block_cab[index], block_category_label[index], on);
        openrig_ui_set_text_color(block_model_label[index], on ? OPENRIG_UI_COLOR_MUTED : OPENRIG_UI_COLOR_ICON_OFF);
#else
        openrig_ui_style_block(block_card[index], block_icon[index], style, on);
#endif
        openrig_ui_set_hidden(block_card[index], 0);
    }
}

static void openrig_ui_refresh_global(const OpenRigStatus* status)
{
    if (current_view != OPENRIG_VIEW_GLOBAL)
        return;

    for (uint8_t index = 0; index < OPENRIG_UI_GLOBAL_SLIDER_COUNT; index++)
    {
        uint8_t parameter = global_slider_def[index].parameter;

        // older OpenRig firmware omits newer settings such as the limiter
        openrig_ui_refresh_bar(&global_bar[index], status->parameters_known && status->parameter_valid[parameter],
                               status->parameters[parameter]);
    }

    for (uint8_t index = 0; index < OPENRIG_UI_GLOBAL_TOGGLE_COUNT; index++)
    {
        const OpenRigGlobalToggle* def = &global_toggle_def[index];
        uint8_t known = status->parameters_known && status->parameter_valid[def->parameter];
        uint8_t on = known && (status->parameters[def->parameter] >= 64);
        const char* text = known ? openrig_tr(on ? def->on_text : def->off_text) :
                                   (status->parameters_known ? openrig_tr(TR_NOT_AVAILABLE) : "-");

        if (strcmp(lv_label_get_text(global_toggle_state[index]), text) == 0)
            continue;
        lv_label_set_text(global_toggle_state[index], text);
        openrig_ui_set_card_style(global_toggle[index], on, !known);
        if (on && (def->parameter == OPENRIG_PARAM_BYPASS))
            openrig_ui_set_bg_color(global_toggle[index], OPENRIG_UI_COLOR_ERR);
    }
}

static void openrig_ui_refresh_block_editor(const OpenRigStatus* status)
{
    const OpenRigBlock* block;
    const OpenRigCatalogModel* model;
    const OpenRigCategoryStyle* style;
    char text[64];
    uint8_t on;

    // another preset has other blocks
    if (!status->blocks_known)
        openrig_ui_set_hidden(block_editor_panel, 1);
    if (lv_obj_has_flag(block_editor_panel, LV_OBJ_FLAG_HIDDEN))
        return;

    block = &status->block[editor_block];
    model = openrig_catalog_find_model(block->category, block->model);
    style = openrig_ui_category(block->category);
    on = block->flags & 1U;

    if ((editor_tile.id != editor_block) || (editor_tile.category != block->category) ||
        (editor_tile.model != block->model) || (editor_tile.on != on))
    {
        static const lv_font_t* const fonts[] = { &openrig_bold_28, &openrig_bold_22, &openrig_bold_18 };

        editor_tile.id = editor_block;
        editor_tile.category = block->category;
        editor_tile.model = block->model;
        editor_tile.on = on;
        if (model != NULL)
            snprintf(text, sizeof(text), "%.*s", (int)strcspn(model->name, "("), model->name);
        else
            snprintf(text, sizeof(text), "%s %u", openrig_catalog_category_name(block->category), block->model);
        openrig_ui_fit_text(block_editor_title, text, 396, 40, fonts, 3, NULL);
        lv_obj_set_height(block_editor_title, 34);
        lv_label_set_text(block_editor_title, text);
        lv_img_set_src(block_editor_icon, openrig_icon_large[style->icon]);
        openrig_ui_style_block(block_editor_header, block_editor_icon, style, on);
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
        // the picture of the pedal instead of the symbol
        openrig_ui_set_hidden(block_editor_icon,
                              openrig_ui_show_pedal(editor_image, NULL, &editor_skin, block->category, status->active_slot,
                                                    60, 58));
        lv_obj_align(editor_image, LV_ALIGN_LEFT_MID, 8, 0);
#endif
        lv_label_set_text(block_editor_state, openrig_tr(on ? TR_ON : TR_OFF));

        for (uint8_t index = 0; index < OPENRIG_BLOCK_PARAMETER_COUNT; index++)
        {
            OpenRigBar* bar = &block_editor_bar[index];
            uint8_t used = (model == NULL) || (model->parameter_used_mask & (1U << index));

            snprintf(text, sizeof(text), "Param %u", (unsigned)index + 1);
            lv_label_set_text(bar->name, (model != NULL) ? model->parameter[index] : text);
            bar->color = style->color;
            lv_obj_invalidate(bar->box);
            bar->known = 0;
            openrig_ui_set_hidden(bar->box, !used);
        }
    }

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    // the models of this block, the chosen one lit
    if ((model_shown_block != editor_block) || (model_shown_category != block->category) ||
        (model_shown_model != block->model) || (model_shown_on != on))
    {
        uint8_t count = 0;
        lv_coord_t top;
        lv_coord_t width;

        model_shown_block = editor_block;
        model_shown_category = block->category;
        model_shown_model = block->model;
        model_shown_on = on;
        while ((count < OPENRIG_UI_MODEL_BUTTONS) && (openrig_catalog_find_model(block->category, count) != NULL))
            count++;
        model_shown = (count > 1) ? count : 0;
        width = (count > 1) ? (lv_coord_t)((796 - (4 * (count - 1))) / count) : 0;
        for (uint8_t index = 0; index < OPENRIG_UI_MODEL_BUTTONS; index++)
        {
            const OpenRigCatalogModel* entry = openrig_catalog_find_model(block->category, index);
            uint8_t chosen = (index == block->model);

            openrig_ui_set_hidden(model_button[index], (index >= model_shown) || (entry == NULL));
            if ((index >= model_shown) || (entry == NULL))
                continue;
            lv_obj_set_pos(model_button[index], 2 + (index * (width + 4)), 74);
            lv_obj_set_size(model_button[index], width, 56);
            lv_obj_set_width(model_caption[index], width);
            snprintf(text, sizeof(text), "%.*s", (int)strcspn(entry->name, "("), entry->name);
            lv_label_set_text(model_caption[index], text);
            lv_obj_set_style_bg_color(model_button[index], lv_color_hex(chosen ? style->color : OPENRIG_UI_COLOR_PANEL),
                                      LV_PART_MAIN);
            openrig_ui_set_text_color(model_caption[index], chosen ? OPENRIG_UI_COLOR_BG : OPENRIG_UI_COLOR_TEXT);
        }
        // the bars make room for the row
        top = model_shown ? 134 : 74;
        for (uint8_t index = 0; index < OPENRIG_BLOCK_PARAMETER_COUNT; index++)
        {
            OpenRigBar* bar = &block_editor_bar[index];
            lv_coord_t height = 422 - top;

            lv_obj_set_pos(bar->box, 2 + (index * 200), top);
            lv_obj_set_height(bar->box, height);
            lv_obj_set_y(bar->value, height - lv_font_get_line_height(&openrig_bold_52) - 4);
            lv_obj_invalidate(bar->box);
            bar->known = 0;
        }
    }
#endif

    for (uint8_t index = 0; index < OPENRIG_BLOCK_PARAMETER_COUNT; index++)
        openrig_ui_refresh_bar(&block_editor_bar[index], 1, block->parameter[index]);
}

static uint32_t openrig_ui_tuner_color(int cents)
{
    if (abs(cents) <= OPENRIG_UI_IN_TUNE_CENTS)
        return OPENRIG_UI_COLOR_IN_TUNE;
    return (abs(cents) <= OPENRIG_UI_CLOSE_CENTS) ? OPENRIG_UI_COLOR_WARN : OPENRIG_UI_COLOR_ERR;
}

static void openrig_ui_refresh_tuner(const OpenRigStatus* status)
{
    char text[32];
    uint8_t has_note = status->tuner_active && (status->tuner_note > 0);
    uint8_t note = has_note ? status->tuner_note : 0;
    int cents = status->tuner_cents;
    int16_t target_x16;
    int16_t shown_cents;
    uint32_t color;

    if (!status->tuner_on)
    {
        if (!lv_obj_has_flag(tuner_panel, LV_OBJ_FLAG_HIDDEN))
            lv_obj_add_flag(tuner_panel, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    if (lv_obj_has_flag(tuner_panel, LV_OBJ_FLAG_HIDDEN))
    {
        lv_obj_clear_flag(tuner_panel, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(tuner_panel);
        openrig_ui_raise_lock();
        tuner_shown_note = 0xFF;
    }

    if (!has_note)
    {
        if (tuner_shown_note == 0)
            return;
        tuner_shown_note = 0;
        lv_label_set_text(tuner_note_label, "-");
        lv_obj_set_style_text_color(tuner_note_label, lv_color_hex(OPENRIG_UI_COLOR_ICON_OFF), LV_PART_MAIN);
        lv_obj_align(tuner_note_label, LV_ALIGN_TOP_MID, 0, 165);
        lv_label_set_text(tuner_sharp_label, "");
        lv_label_set_text(tuner_octave_label, "");
        lv_obj_set_style_text_font(tuner_cents_label, &openrig_bold_28, LV_PART_MAIN);
        lv_label_set_text(tuner_cents_label, openrig_tr(TR_PLAY_STRING));
        lv_obj_set_style_text_color(tuner_cents_label, lv_color_hex(OPENRIG_UI_COLOR_MUTED), LV_PART_MAIN);
        lv_obj_set_style_text_color(tuner_flat_arrow, lv_color_hex(OPENRIG_UI_COLOR_LINE), LV_PART_MAIN);
        lv_obj_set_style_text_color(tuner_sharp_arrow, lv_color_hex(OPENRIG_UI_COLOR_LINE), LV_PART_MAIN);
        lv_obj_add_flag(tuner_needle, LV_OBJ_FLAG_HIDDEN);
        openrig_ui_light_ticks(0, 0, 0);
        return;
    }

    if (cents > OPENRIG_UI_CENTS_RANGE)
        cents = OPENRIG_UI_CENTS_RANGE;
    if (cents < -OPENRIG_UI_CENTS_RANGE)
        cents = -OPENRIG_UI_CENTS_RANGE;
    target_x16 = (int16_t)(cents * 16);

    // A new note snaps the needle; within a note it eases halfway per refresh to hide jitter.
    if (note != tuner_shown_note)
    {
        tuner_shown_note = note;
        tuner_shown_x16 = target_x16;
        tuner_shown_color = 0;
        lv_obj_set_style_text_font(tuner_cents_label, &openrig_bold_36, LV_PART_MAIN);
        snprintf(text, sizeof(text), "%c", note_name[note % 12][0]);
        lv_label_set_text(tuner_note_label, text);
        lv_label_set_text(tuner_sharp_label, note_name[note % 12][1] == '#' ? "#" : "");
        snprintf(text, sizeof(text), "%d", (note / 12) - 1);
        lv_label_set_text(tuner_octave_label, text);
        lv_obj_align(tuner_note_label, LV_ALIGN_TOP_MID, (note_name[note % 12][1] == '#') ? -16 : 0, 165);
        lv_obj_align_to(tuner_sharp_label, tuner_note_label, LV_ALIGN_OUT_RIGHT_TOP, 2, 28);
        lv_obj_align_to(tuner_octave_label, tuner_note_label, LV_ALIGN_OUT_RIGHT_BOTTOM, 4, -26);
        lv_obj_clear_flag(tuner_needle, LV_OBJ_FLAG_HIDDEN);
    }
    else if (tuner_shown_x16 != target_x16)
    {
        int16_t step = (int16_t)((target_x16 - tuner_shown_x16) / 2);
        tuner_shown_x16 = (int16_t)(tuner_shown_x16 + (step != 0 ? step : (target_x16 - tuner_shown_x16)));
    }
    else if ((status->tuner_cents == shown.tuner_cents) && shown_valid && shown.tuner_on)
    {
        return;
    }

    shown_cents = (int16_t)(tuner_shown_x16 / 16);
    openrig_ui_place_tuner_line(tuner_needle, tuner_needle_points, tuner_shown_x16, OPENRIG_UI_TUNER_NEEDLE_IN,
                                OPENRIG_UI_TUNER_NEEDLE_OUT);
    openrig_ui_light_ticks(1, shown_cents, openrig_ui_tuner_color(status->tuner_cents));

    snprintf(text, sizeof(text), openrig_tr(TR_CENTS), status->tuner_cents);
    openrig_ui_set_text_if_changed(tuner_cents_label, text);

    color = openrig_ui_tuner_color(status->tuner_cents);
    // the arrows point the way to tune; both light up when it is right
    openrig_ui_set_text_color(tuner_flat_arrow, ((color == OPENRIG_UI_COLOR_IN_TUNE) || (status->tuner_cents < 0)) ?
                                                color : OPENRIG_UI_COLOR_LINE);
    openrig_ui_set_text_color(tuner_sharp_arrow, ((color == OPENRIG_UI_COLOR_IN_TUNE) || (status->tuner_cents > 0)) ?
                                                 color : OPENRIG_UI_COLOR_LINE);
    if (color != tuner_shown_color)
    {
        lv_color_t value = lv_color_hex(color);
        uint8_t in_tune = color == OPENRIG_UI_COLOR_IN_TUNE;

        tuner_shown_color = color;
        lv_obj_set_style_line_color(tuner_needle, value, LV_PART_MAIN);
        lv_obj_set_style_text_color(tuner_note_label, in_tune ? value : lv_color_hex(OPENRIG_UI_COLOR_TEXT),
                                    LV_PART_MAIN);
        lv_obj_set_style_text_color(tuner_sharp_label, in_tune ? value : lv_color_hex(OPENRIG_UI_COLOR_TEXT),
                                    LV_PART_MAIN);
        lv_obj_set_style_text_color(tuner_cents_label, value, LV_PART_MAIN);
    }
}

// The amps that are on: "Vox AC30 Top Boost + NAM capture"
static void openrig_ui_refresh_amp(const OpenRigStatus* status)
{
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    // the IK protocol has no name of the tone model
    char line[32];

    snprintf(line, sizeof(line), "ToneX One   %u / %u", (unsigned)status->active_slot + 1, OPENRIG_PRESET_COUNT);
    openrig_ui_set_text_if_changed(amp_name_label, status->connected ? line : "");
    return;
#endif
    static char shown_name[100];
    char text[100] = "";
    size_t used = 0;

    // the old name stays while the next preset loads
    if (status->connected && !status->blocks_known)
        return;

    for (uint8_t index = 0; (index < OPENRIG_BLOCK_COUNT) && status->blocks_known; index++)
    {
        const OpenRigBlock* block = &status->block[status->chain_order[index]];
        const OpenRigCatalogModel* model;
        const char* name = "NAM capture";
        size_t length;

        if ((block->category != 32) || ((block->flags & 1U) == 0))
            continue;
        if (block->model != 0)
        {
            model = openrig_catalog_find_model(block->category, block->model);
            name = (model != NULL) ? model->name : "Amp";
        }
        // without the description in brackets
        length = strcspn(name, "(");
        while ((length > 0) && (name[length - 1] == ' '))
            length--;
        used += (size_t)snprintf(text + used, sizeof(text) - used, "%s%.*s", used ? "  +  " : "", (int)length, name);
        if (used >= sizeof(text))
            break;
    }

    if (strcmp(text, shown_name) != 0)
    {
        static const lv_font_t* const fonts[] = { &openrig_bold_28, &openrig_bold_22, &openrig_bold_18 };

        strcpy(shown_name, text);
        openrig_ui_fit_text(amp_name_label, text, 424, 38, fonts, 3, NULL);
        lv_obj_set_height(amp_name_label, 34);
        lv_label_set_text(amp_name_label, text);
    }
}

static void openrig_ui_refresh_tone(const OpenRigStatus* status, uint8_t ready)
{
    static const lv_font_t* const fonts[] = { &openrig_bold_36, &openrig_bold_28, &openrig_bold_22 };
    uint8_t known = status->parameters_known && status->parameter_valid[OPENRIG_PARAM_BYPASS];
    uint8_t bypassed = known && (status->parameters[OPENRIG_PARAM_BYPASS] >= 64);
    const char* bypass_text = known ? openrig_tr(bypassed ? TR_BYPASSED : TR_ACTIVE) : "-";
    const char* name = ready ? status->preset_name : openrig_tr(TR_WAITING);
    char text[8];

    openrig_ui_set_hidden(bypass_badge, !bypassed);
    openrig_ui_set_hidden(amp_name_label, bypassed);
    if (current_view != OPENRIG_VIEW_TONE)
        return;

    snprintf(text, sizeof(text), "%u", (unsigned)status->active_slot + 1);
    openrig_ui_set_text_if_changed(tone_number_label, ready ? text : "-");
    if (strcmp(lv_label_get_text(tone_name_label), name) != 0)
    {
        const lv_font_t* font = openrig_ui_fit_text(tone_name_label, name,
                                                    lv_obj_get_style_width(tone_name_label, LV_PART_MAIN), 48, fonts, 3,
                                                    NULL);

        lv_obj_set_height(tone_name_label, lv_font_get_line_height(font));
        lv_obj_set_y(tone_name_label, (70 - lv_font_get_line_height(font)) / 2);
        lv_label_set_text(tone_name_label, name);
    }
    for (uint8_t index = 0; index < OPENRIG_UI_TONE_KNOB_COUNT; index++)
    {
        uint8_t parameter = tone_knob_def[index].parameter;

        // between two presets the bars keep the old values
        if (status->parameters_known || !ready)
            openrig_ui_refresh_bar(&tone_bar[index], ready && status->parameter_valid[parameter],
                                   status->parameters[parameter]);
    }

    if (strcmp(lv_label_get_text(tone_bypass_label), bypass_text) != 0)
    {
        lv_label_set_text(tone_bypass_label, bypass_text);
        openrig_ui_set_bg_color(tone_bypass, bypassed ? OPENRIG_UI_COLOR_ERR : OPENRIG_UI_COLOR_PANEL);
    }
}

static void openrig_ui_refresh_choices(const OpenRigStatus* status)
{
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    (void)status;
#else
    char text[32];

    if (current_view != OPENRIG_VIEW_GLOBAL)
        return;

    for (uint8_t index = 0; index < OPENRIG_UI_CHOICE_COUNT; index++)
    {
        const OpenRigChoice* choice = &choice_def[index];
        uint8_t value = status->parameters[choice->parameter];

        if (!status->parameters_known || !status->parameter_valid[choice->parameter])
            snprintf(text, sizeof(text), "%s", status->parameters_known ? openrig_tr(TR_NOT_AVAILABLE) : "-");
        else if (choice->count == 0)
            snprintf(text, sizeof(text), "%u %s", (unsigned)value + 1,
                     (value < OPENRIG_PRESET_COUNT) ? status->preset[value].name : "");
        else if (choice->numbered)
            snprintf(text, sizeof(text), "%u", (unsigned)value + 1);
        else
            {
            const OpenRigChoiceValue* chosen = &choice->value[openrig_ui_choice_index(choice, value)];

            snprintf(text, sizeof(text), "%s", (chosen->name != NULL) ? chosen->name : openrig_tr(chosen->text));
        }

        if (strcmp(lv_label_get_text(choice_value_label[index]), text) != 0)
        {
            // long preset names are shortened by the label itself, so pick a font first
            lv_coord_t width = lv_txt_get_width(text, strlen(text), &openrig_bold_28, 0, LV_TEXT_FLAG_NONE);
            lv_obj_set_style_text_font(choice_value_label[index], (width > 256) ? &openrig_bold_18 : &openrig_bold_28,
                                       LV_PART_MAIN);
            lv_label_set_text(choice_value_label[index], text);
        }
    }
#endif
}

static void openrig_ui_refresh_looper(const OpenRigStatus* status, uint8_t ready)
{
    static const uint32_t state_color[4] =
    {
        OPENRIG_UI_COLOR_PANEL, OPENRIG_UI_COLOR_ERR, OPENRIG_UI_COLOR_IN_TUNE, OPENRIG_UI_COLOR_WARN
    };
    uint8_t usable = ready && status->has_looper && status->looper.known;
    char text[32];

    if (current_view != OPENRIG_VIEW_LOOPER)
        return;

    openrig_ui_set_text_if_changed(looper_message_label, usable ? "" :
                                   (!ready ? openrig_tr(TR_WAITING) :
                                    (status->has_looper ? openrig_tr(TR_LOADING_LOOPER) : openrig_tr(TR_NO_LOOPER))));
    openrig_ui_set_hidden(looper_stop_all, !usable);
    openrig_ui_set_hidden(looper_memory_label, !usable);
    snprintf(text, sizeof(text), openrig_tr(TR_MEMORY), status->looper.memory_used);
    openrig_ui_set_text_if_changed(looper_memory_label, text);

    for (uint8_t loop = 0; loop < OPENRIG_LOOP_COUNT; loop++)
    {
        uint8_t state = status->looper.state[loop] & 3U;
        uint32_t title = (loop == status->looper.selected) ? OPENRIG_UI_COLOR_ACCENT : OPENRIG_UI_COLOR_TEXT;

        openrig_ui_set_hidden(looper_card[loop], !usable);
        if (!usable)
            continue;

        snprintf(text, sizeof(text), openrig_tr(TR_LOOP), (unsigned)loop + 1);
        openrig_ui_set_text_if_changed(looper_title[loop], text);
        snprintf(text, sizeof(text), "%u.%u s", status->looper.tenths[loop] / 10, status->looper.tenths[loop] % 10);
        openrig_ui_set_text_if_changed(looper_time_label[loop], (state == OPENRIG_LOOP_EMPTY) ? "" : text);
        openrig_ui_refresh_bar(&looper_bar[loop], 1, status->looper.level[loop]);

        if (strcmp(lv_label_get_text(looper_state_label[loop]), openrig_tr(loop_state_name[state])) != 0)
        {
            static const lv_font_t* const fonts[] = { &openrig_bold_36, &openrig_bold_28 };
            uint32_t color = (state == OPENRIG_LOOP_EMPTY) ? OPENRIG_UI_COLOR_TEXT : OPENRIG_UI_COLOR_BG;

            lv_label_set_text(looper_state_label[loop], openrig_tr(loop_state_name[state]));
            openrig_ui_fit_text(looper_tap_label[loop], openrig_tr(loop_tap_name[state]), 254, 48, fonts, 2, NULL);
            lv_label_set_text(looper_tap_label[loop], openrig_tr(loop_tap_name[state]));
            openrig_ui_set_bg_color(looper_tap[loop], state_color[state]);
            openrig_ui_set_text_color(looper_state_label[loop], color);
            openrig_ui_set_text_color(looper_tap_label[loop], color);
        }
        openrig_ui_set_text_color(looper_title[loop], title);
    }
}

void openrig_ui_refresh(void)
{
    static OpenRigStatus status;        // too large for the task stack next to LVGL
    uint32_t now = openrig_ui_now_ms();
    uint8_t ready;

    if (!initialized || ((now - last_refresh_ms) < OPENRIG_UI_REFRESH_MS))
        return;
    last_refresh_ms = now;

    if (!openrig_usb_get_status(&status))
        return;

    ready = status.connected && (status.hello_status == OPENRIG_HELLO_OK);
    if (!ready)
    {
        blocks_request_sent = 0;
        parameters_request_sent = 0;
        meters_request_sent = 0;
    }
    else if (!meters_request_sent)
    {
        // for the clipping warning
        openrig_usb_set_meters(1);
        meters_request_sent = 1;
    }
    else if ((current_view == OPENRIG_VIEW_BLOCKS) && !blocks_request_sent)
    {
        openrig_usb_request_blocks();
        blocks_request_sent = 1;
    }
    else if (!status.blocks_known && !blocks_request_sent)
    {
        // One read per connection, whichever view is open: later preset changes are pushed by the
        // pedal. MIDI and footswitch effects need to know the blocks too.
        openrig_usb_request_blocks();
        blocks_request_sent = 1;
    }
    else if (!parameters_request_sent)
    {
        openrig_usb_request_parameters();
        parameters_request_sent = 1;
    }

    if (current_view != looper_view_sent)
    {
        openrig_usb_set_looper_view(current_view == OPENRIG_VIEW_LOOPER);
        looper_view_sent = current_view;
    }
    if (!ready)
        looper_view_sent = 0xFF;

    openrig_ui_refresh_language();
    openrig_ui_refresh_tuner(&status);
    openrig_ui_refresh_stage(&status, ready);
    openrig_ui_refresh_amp(&status);
    openrig_ui_refresh_clip(&status);
    openrig_ui_refresh_presets(&status, ready);
    openrig_ui_refresh_skins(&status, ready);
    openrig_ui_refresh_blocks(&status, ready);
    openrig_ui_refresh_global(&status);
    openrig_ui_refresh_tone(&status, ready);
    openrig_ui_refresh_choices(&status);
    openrig_ui_refresh_looper(&status, ready);
    openrig_ui_refresh_block_editor(&status);
    openrig_ui_refresh_buttons();
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    openrig_ui_refresh_wifi();
#endif
    openrig_settings_save();
    openrig_diag_save(now);
    shown = status;
    shown_valid = 1;
}

void openrig_ui_set_bt_status(uint8_t connected)
{
    bt_connected = connected;
    if (initialized)
        lv_obj_set_style_text_color(bt_label, lv_color_hex(bt_connected ? OPENRIG_UI_COLOR_BT :
                                                           OPENRIG_UI_COLOR_ICON_OFF), LV_PART_MAIN);
}

#elif !CONFIG_TONEX_CONTROLLER_OPENRIG_CONTROLLER

#include "openrig_ui.h"

void openrig_ui_init(void)
{
}

void openrig_ui_refresh(void)
{
}

void openrig_ui_set_bt_status(uint8_t connected)
{
    (void)connected;
}

#endif
