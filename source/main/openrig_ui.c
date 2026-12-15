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

#include "esp_timer.h"
#include "lvgl.h"

#include "openrig_catalog.h"
#include "openrig_icons.h"
#include "openrig_skins.h"
#include "openrig_usb.h"

LV_FONT_DECLARE(openrig_font_note);
LV_FONT_DECLARE(openrig_font_number);
LV_FONT_DECLARE(openrig_font_name);

#define OPENRIG_UI_REFRESH_MS       40
// Warm palette. The panel shows 5-6-5 bits: the dark colours are exact in it, others would look tinted.
#define OPENRIG_UI_COLOR_BG         0x211C18
#define OPENRIG_UI_COLOR_PANEL      0x292421
#define OPENRIG_UI_COLOR_ACCENT     0xD97757
#define OPENRIG_UI_COLOR_TEXT       0xF0EEE6
#define OPENRIG_UI_COLOR_MUTED      0xC2BCB0
#define OPENRIG_UI_COLOR_IN_TUNE    0x4CD17A
#define OPENRIG_UI_COLOR_WARN       0xF2B13C
#define OPENRIG_UI_COLOR_ERR        0xEF5B5B
#define OPENRIG_UI_COLOR_ON         0x422818
#define OPENRIG_UI_COLOR_OFF        0x312C29
#define OPENRIG_UI_COLOR_EMPTY      0x292018
#define OPENRIG_UI_COLOR_ICON_OFF   0x5A554A
#define OPENRIG_UI_COLOR_LINE       0x4A4139
#define OPENRIG_UI_COLOR_AMP        0xE8C9B8
#define OPENRIG_UI_COLOR_BT         0x4DA3FF
#define OPENRIG_UI_COLOR_NAV_ACTIVE 0x393029
#define OPENRIG_UI_STAGE_NAME_WIDTH 768
#define OPENRIG_UI_BLOCK_NAME_WIDTH 96
#define OPENRIG_UI_CHAIN_CHIP_WIDTH 48
#define OPENRIG_UI_CHAIN_CHIP_STEP  53
#define OPENRIG_UI_TUNER_CX         400
#define OPENRIG_UI_TUNER_CY         450
#define OPENRIG_UI_TUNER_RADIUS     330
#define OPENRIG_UI_TUNER_SWEEP      100
#define OPENRIG_UI_TUNER_NEEDLE_IN  268
#define OPENRIG_UI_TUNER_NEEDLE_OUT 312
#define OPENRIG_UI_CENTS_RANGE      50
#define OPENRIG_UI_IN_TUNE_CENTS    3
#define OPENRIG_UI_CLOSE_CENTS      15
#define OPENRIG_UI_KNOB_SIZE        136
#define OPENRIG_UI_GLOBAL_KNOB_SIZE 128
#define OPENRIG_UI_VIEW_COUNT       6
#define OPENRIG_UI_TONE_KNOB_COUNT  5
#define OPENRIG_UI_CHOICE_COUNT     7
#define OPENRIG_UI_PEDAL_PAGES      2
#define OPENRIG_UI_PICKER_CARDS     9
#define OPENRIG_UI_SKIN_NOT_SHOWN   0xFE
#define OPENRIG_UI_CHAIN_LARGE_MAX  8
#define OPENRIG_UI_CHAIN_MEDIUM_MAX 11
#define OPENRIG_UI_CHAIN_HEIGHT     132
#define OPENRIG_UI_PRESET_NAME_WIDTH 116
#define OPENRIG_UI_GLOBAL_SLIDER_COUNT 3
#define OPENRIG_UI_GLOBAL_TOGGLE_COUNT 6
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
    OPENRIG_FORMAT_LIMITER_CEILING
};

typedef struct
{
    uint8_t parameter;
    uint8_t format;
    const char* name;
} OpenRigGlobalSlider;

typedef struct
{
    uint8_t parameter;
    const char* name;
    const char* on_text;
    const char* off_text;
} OpenRigGlobalToggle;

typedef struct
{
    uint8_t id;
    uint8_t kind;
} OpenRigSliderContext;

typedef struct
{
    uint8_t id;
    uint8_t long_pressed;
} OpenRigBlockContext;

static const char* const note_name[12] =
{
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};

static const char* const view_name[OPENRIG_UI_VIEW_COUNT] =
{
    "STAGE", "PRESETS", "BLOCKS", "TONE", "LOOPER", "PEDAL"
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
    { 32, OPENRIG_ICON_AMP, 0xFF4D4D, "Amp" },
    { 33, OPENRIG_ICON_CAB, 0xC08457, "Cab" },
};

static const OpenRigCategoryStyle unknown_category_style =
{
    0, OPENRIG_ICON_UNKNOWN, OPENRIG_UI_COLOR_MUTED, "?"
};

// Pedal-wide settings from the public OpenRig parameter table (sysex-protocol.md 4.3).
static const OpenRigGlobalSlider global_slider_def[OPENRIG_UI_GLOBAL_SLIDER_COUNT] =
{
    { OPENRIG_PARAM_INPUT_TRIM, OPENRIG_FORMAT_INPUT_TRIM, "Input Trim" },
    { OPENRIG_PARAM_HP_BOOST, OPENRIG_FORMAT_PERCENT, "Phones Boost" },
    { OPENRIG_PARAM_LIMITER_CEIL, OPENRIG_FORMAT_LIMITER_CEILING, "Limiter Ceiling" },
};

static const OpenRigGlobalToggle global_toggle_def[OPENRIG_UI_GLOBAL_TOGGLE_COUNT] =
{
    { OPENRIG_PARAM_BYPASS, "Bypass", "BYPASSED", "ACTIVE" },
    // Off: Volume is saved per preset. On: Volume follows the pedal knob for every preset.
    { OPENRIG_PARAM_VOL_FOLLOWS_KNOB, "Volume Source", "KNOB", "PRESET" },
    { OPENRIG_PARAM_TRAILS, "Trails", "ON", "OFF" },
    { OPENRIG_PARAM_TUNER_MUTE, "Tuner Mute", "ON", "OFF" },
    { OPENRIG_PARAM_KILL_DRY, "Delay Kill Dry", "ON", "OFF" },
    { OPENRIG_PARAM_LIMITER, "Limiter", "ON", "OFF" },
};

// The knobs of the pedal itself, saved with the preset
static const OpenRigGlobalSlider tone_knob_def[OPENRIG_UI_TONE_KNOB_COUNT] =
{
    { OPENRIG_PARAM_GAIN, OPENRIG_FORMAT_PERCENT, "Gain" },
    { OPENRIG_PARAM_BASS, OPENRIG_FORMAT_PERCENT, "Bass" },
    { OPENRIG_PARAM_MID, OPENRIG_FORMAT_PERCENT, "Mid" },
    { OPENRIG_PARAM_TREBLE, OPENRIG_FORMAT_PERCENT, "Treble" },
    { OPENRIG_PARAM_VOLUME, OPENRIG_FORMAT_PERCENT, "Volume" },
};

// Settings with a list of values. "send" is what SET_PARAM gets, "upto" the highest value that
// the pedal reports for the choice.
typedef struct
{
    const char* name;
    uint8_t send;
    uint8_t upto;
} OpenRigChoiceValue;

typedef struct
{
    uint8_t parameter;
    uint8_t count;              // 0: a preset slot
    const char* name;
    OpenRigChoiceValue value[5];
} OpenRigChoice;

static const OpenRigChoice choice_def[OPENRIG_UI_CHOICE_COUNT] =
{
    { OPENRIG_PARAM_FOOTSWITCH, 5, "Pedal footswitch",
      { { "A/B", 0, 29 }, { "Stomp", 45, 59 }, { "Cycle", 74, 87 }, { "Looper", 100, 113 },
        { "Pedalboard", 127, 127 } } },
    { OPENRIG_PARAM_SLOT_A, 0, "A/B: preset A", { { NULL, 0, 0 } } },
    { OPENRIG_PARAM_SLOT_B, 0, "A/B: preset B", { { NULL, 0, 0 } } },
    { OPENRIG_PARAM_HOLD_ACTION, 2, "Pedal 3 s hold", { { "Tuner", 0, 63 }, { "Bypass", 127, 127 } } },
    { OPENRIG_PARAM_PHONES_OUT, 4, "Phones / line out",
      { { "Stereo amp", 0, 0 }, { "L amp, R dry", 1, 1 }, { "Stereo dry", 2, 2 }, { "Off", 3, 127 } } },
    { OPENRIG_PARAM_USB_OUT, 4, "USB output",
      { { "Stereo amp", 0, 0 }, { "L amp, R dry", 1, 1 }, { "Stereo dry", 2, 2 }, { "Off", 3, 127 } } },
    { OPENRIG_PARAM_COLOUR, 8, "Preset colour", { { NULL, 0, 0 } } },
};

static const char* const loop_state_name[4] = { "EMPTY", "RECORDING", "PLAYING", "MUTED" };
// what a tap does next (sysex-protocol.md 4.7, op 2)
static const char* const loop_tap_name[4] = { "RECORD", "PLAY", "MUTE", "UNMUTE" };

static lv_obj_t* stage_panel;
static lv_obj_t* preset_panel;
static lv_obj_t* blocks_panel;
static lv_obj_t* global_panel;
static lv_obj_t* global_page[OPENRIG_UI_PEDAL_PAGES];
static lv_obj_t* tone_panel;
static lv_obj_t* tone_knob[OPENRIG_UI_TONE_KNOB_COUNT];
static lv_obj_t* tone_value_label[OPENRIG_UI_TONE_KNOB_COUNT];
static lv_obj_t* tone_bypass;
static lv_obj_t* tone_bypass_label;
static lv_obj_t* tone_preset_label;
static lv_obj_t* looper_panel;
static lv_obj_t* looper_message_label;
static lv_obj_t* looper_memory_label;
static lv_obj_t* looper_card[OPENRIG_LOOP_COUNT];
static lv_obj_t* looper_state_label[OPENRIG_LOOP_COUNT];
static lv_obj_t* looper_time_label[OPENRIG_LOOP_COUNT];
static lv_obj_t* looper_tap[OPENRIG_LOOP_COUNT];
static lv_obj_t* looper_tap_label[OPENRIG_LOOP_COUNT];
static lv_obj_t* looper_knob[OPENRIG_LOOP_COUNT];
static lv_obj_t* looper_level_label[OPENRIG_LOOP_COUNT];
static lv_obj_t* looper_stop_all;
static lv_obj_t* choice_value_label[OPENRIG_UI_CHOICE_COUNT];
static lv_obj_t* amp_name_label;
static lv_obj_t* bt_label;
static lv_obj_t* skin_card;
static lv_obj_t* skin_image;
static lv_obj_t* skin_hint_label;
static lv_obj_t* preset_number[OPENRIG_PRESET_COUNT];
static lv_obj_t* preset_image[OPENRIG_PRESET_COUNT];
static lv_obj_t* picker_panel;
static lv_obj_t* picker_title;
static lv_obj_t* picker_page_label;
static lv_obj_t* picker_card[OPENRIG_UI_PICKER_CARDS];
static lv_obj_t* picker_image[OPENRIG_UI_PICKER_CARDS];
static lv_obj_t* swap_button;
static lv_obj_t* swap_label;
static OpenRigSkin stage_skin;
static OpenRigSkin preset_skin[OPENRIG_PRESET_COUNT];
static OpenRigSkin picker_skin[OPENRIG_UI_PICKER_CARDS];
static uint8_t picker_slot;
static uint8_t picker_page;
static uint8_t swiped;
static lv_obj_t* bypass_badge;
static lv_obj_t* nav_button[OPENRIG_UI_VIEW_COUNT];
static lv_obj_t* nav_label[OPENRIG_UI_VIEW_COUNT];
static lv_obj_t* preset_number_label;
static lv_obj_t* preset_name_label;
static lv_obj_t* status_label;
static lv_obj_t* preset_card[OPENRIG_PRESET_COUNT];
static lv_obj_t* preset_grid_name_label[OPENRIG_PRESET_COUNT];
static lv_obj_t* block_card[OPENRIG_BLOCK_COUNT];
static lv_obj_t* block_icon[OPENRIG_BLOCK_COUNT];
static lv_obj_t* block_category_label[OPENRIG_BLOCK_COUNT];
static lv_obj_t* block_model_label[OPENRIG_BLOCK_COUNT];
static lv_obj_t* chain_panel;
static lv_obj_t* chain_line;
static lv_obj_t* chain_message_label;
static lv_obj_t* chain_chip[OPENRIG_BLOCK_COUNT];
static lv_obj_t* chain_icon[OPENRIG_BLOCK_COUNT];
static lv_obj_t* chain_label[OPENRIG_BLOCK_COUNT];
static lv_obj_t* block_editor_icon;
static lv_obj_t* block_loading_label;
static lv_obj_t* block_hint_label;
static lv_obj_t* global_knob[OPENRIG_UI_GLOBAL_SLIDER_COUNT];
static lv_obj_t* global_value_label[OPENRIG_UI_GLOBAL_SLIDER_COUNT];
static lv_obj_t* global_unit_label[OPENRIG_UI_GLOBAL_SLIDER_COUNT];
static lv_obj_t* global_toggle[OPENRIG_UI_GLOBAL_TOGGLE_COUNT];
static lv_obj_t* global_toggle_state[OPENRIG_UI_GLOBAL_TOGGLE_COUNT];
static lv_obj_t* block_editor_panel;
static lv_obj_t* block_editor_title;
static lv_obj_t* block_editor_card[OPENRIG_BLOCK_PARAMETER_COUNT];
static lv_obj_t* block_editor_parameter_label[OPENRIG_BLOCK_PARAMETER_COUNT];
static lv_obj_t* block_editor_knob[OPENRIG_BLOCK_PARAMETER_COUNT];
static lv_obj_t* block_editor_face[OPENRIG_BLOCK_PARAMETER_COUNT];
static lv_obj_t* block_editor_value_label[OPENRIG_BLOCK_PARAMETER_COUNT];
static lv_obj_t* tuner_panel;
static lv_obj_t* tuner_meter;
static lv_meter_indicator_t* tuner_lit_ticks;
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
static uint32_t last_refresh_ms;
static uint8_t initialized;
static uint8_t current_view;
static uint8_t editor_block;
static uint8_t ui_updating;
static uint8_t blocks_request_sent;
static uint8_t parameters_request_sent;
static uint8_t looper_view_sent = 0xFF;

static uint8_t bt_connected;
static OpenRigSliderContext tone_context[OPENRIG_UI_TONE_KNOB_COUNT];
static OpenRigSliderContext looper_context[OPENRIG_LOOP_COUNT];
static uint8_t choice_context[OPENRIG_UI_CHOICE_COUNT][2];

static uint8_t preset_slot_context[OPENRIG_PRESET_COUNT];
static enum OpenRigView view_context[OPENRIG_UI_VIEW_COUNT];
static OpenRigBlockContext block_context[OPENRIG_BLOCK_COUNT];
static OpenRigSliderContext global_slider_context[OPENRIG_UI_GLOBAL_SLIDER_COUNT];
static uint8_t global_toggle_context[OPENRIG_UI_GLOBAL_TOGGLE_COUNT];
static OpenRigSliderContext editor_slider_context[OPENRIG_BLOCK_PARAMETER_COUNT];
static char editor_parameter_name[OPENRIG_BLOCK_PARAMETER_COUNT][32];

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

static void openrig_ui_set_card_style(lv_obj_t* card, uint8_t active, uint8_t empty)
{
    uint32_t color = empty ? OPENRIG_UI_COLOR_EMPTY :
                     (active ? OPENRIG_UI_COLOR_ON : OPENRIG_UI_COLOR_OFF);
    lv_obj_set_style_bg_color(card, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_border_width(card, active ? 2 : 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(card,
                                  lv_color_hex(active ? OPENRIG_UI_COLOR_ACCENT : OPENRIG_UI_COLOR_PANEL),
                                  LV_PART_MAIN);
}

static void openrig_ui_refresh_tuner(const OpenRigStatus* status);
static void openrig_ui_show_view(enum OpenRigView view);
static void openrig_ui_tuner_tapped(lv_event_t* event);
static void openrig_ui_open_picker(uint8_t slot);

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

// On: tinted card, category-coloured border and icon. Off: neutral card and dimmed icon.
static void openrig_ui_style_block(lv_obj_t* card, lv_obj_t* icon, const OpenRigCategoryStyle* style,
                                   uint8_t on)
{
    lv_color_t accent = lv_color_hex(style->color);
    lv_color_t base = lv_color_hex(OPENRIG_UI_COLOR_OFF);

    lv_obj_set_style_bg_color(card, on ? lv_color_mix(accent, base, 56) : base, LV_PART_MAIN);
    lv_obj_set_style_border_width(card, on ? 2 : 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(card, on ? accent : lv_color_hex(OPENRIG_UI_COLOR_LINE), LV_PART_MAIN);
    lv_obj_set_style_img_recolor(icon, on ? accent : lv_color_hex(OPENRIG_UI_COLOR_ICON_OFF),
                                 LV_PART_MAIN);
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
    lv_obj_t* panels[OPENRIG_UI_VIEW_COUNT] =
    {
        stage_panel, preset_panel, blocks_panel, tone_panel, looper_panel, global_panel
    };

    if ((view >= OPENRIG_UI_VIEW_COUNT) || (current_view == view))
        return;

    current_view = view;
    // The block editor is a modal overlay on Blocks; leaving the view closes it.
    lv_obj_add_flag(block_editor_panel, LV_OBJ_FLAG_HIDDEN);
    for (uint8_t index = 0; index < OPENRIG_UI_VIEW_COUNT; index++)
    {
        if (index == (uint8_t)view)
            lv_obj_clear_flag(panels[index], LV_OBJ_FLAG_HIDDEN);
        else
            lv_obj_add_flag(panels[index], LV_OBJ_FLAG_HIDDEN);

        lv_obj_set_style_bg_color(nav_button[index],
                                  lv_color_hex(index == (uint8_t)view ?
                                               OPENRIG_UI_COLOR_NAV_ACTIVE : OPENRIG_UI_COLOR_PANEL),
                                  LV_PART_MAIN);
        lv_obj_set_style_border_width(nav_button[index], index == (uint8_t)view ? 3 : 0, LV_PART_MAIN);
        lv_obj_set_style_text_color(nav_label[index],
                                    lv_color_hex(index == (uint8_t)view ?
                                                 OPENRIG_UI_COLOR_ACCENT : OPENRIG_UI_COLOR_MUTED),
                                    LV_PART_MAIN);
    }

    if (view == OPENRIG_VIEW_BLOCKS)
        blocks_request_sent = 0;
    else if ((view == OPENRIG_VIEW_GLOBAL) || (view == OPENRIG_VIEW_TONE))
        parameters_request_sent = 0;
}

static void openrig_ui_nav_event(lv_event_t* event)
{
    enum OpenRigView* view = lv_event_get_user_data(event);
    openrig_ui_show_view(*view);
}

static void openrig_ui_preset_event(lv_event_t* event)
{
    uint8_t* slot = lv_event_get_user_data(event);
    uint8_t preset_slot = *slot;

    if (shown_valid && shown.presets_known &&
        ((shown.preset[preset_slot].flags & 1U) != 0))
        openrig_usb_select_preset(preset_slot);
}

static void openrig_ui_block_event(lv_event_t* event)
{
    OpenRigBlockContext* context = lv_event_get_user_data(event);
    lv_event_code_t code = lv_event_get_code(event);
    uint8_t block;

    if (!shown_valid || !shown.blocks_known)
        return;
    // Cards are laid out in signal-chain order; resolve the card position to its block id.
    block = shown.chain_order[context->id];

    if (code == LV_EVENT_PRESSED)
    {
        context->long_pressed = 0;
    }
    else if (code == LV_EVENT_LONG_PRESSED)
    {
        context->long_pressed = 1;
        editor_block = block;
        lv_obj_clear_flag(block_editor_panel, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(block_editor_panel);
    }
    else if ((code == LV_EVENT_CLICKED) && !context->long_pressed)
    {
        openrig_usb_toggle_block_enabled(block);
    }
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
            *unit = "dBFS";
            break;

        default:
            snprintf(text, size, "%u%%", openrig_ui_percent(value));
            *unit = "";
            break;
    }
}

static void openrig_ui_knob_event(lv_event_t* event)
{
    OpenRigSliderContext* context = lv_event_get_user_data(event);
    lv_obj_t* knob = lv_event_get_target(event);
    uint8_t value;
    char text[40];

    if (ui_updating)
        return;

    value = (uint8_t)lv_arc_get_value(knob);
    if (context->kind == OPENRIG_SLIDER_GLOBAL)
    {
        uint8_t index = context->id;
        const char* unit;
        openrig_usb_set_parameter(global_slider_def[index].parameter, value);
        openrig_ui_format_global(text, sizeof(text), &unit, index, value);
        openrig_ui_set_text_if_changed(global_value_label[index], text);
        openrig_ui_set_text_if_changed(global_unit_label[index], unit);
    }
    else if (context->kind == OPENRIG_SLIDER_TONE)
    {
        openrig_usb_set_parameter(tone_knob_def[context->id].parameter, value);
        snprintf(text, sizeof(text), "%u%%", openrig_ui_percent(value));
        openrig_ui_set_text_if_changed(tone_value_label[context->id], text);
    }
    else if (context->kind == OPENRIG_SLIDER_LOOP)
    {
        openrig_usb_looper(OPENRIG_LOOPER_LEVEL, context->id, value);
        snprintf(text, sizeof(text), "%u%%", openrig_ui_percent(value));
        openrig_ui_set_text_if_changed(looper_level_label[context->id], text);
    }
    else
    {
        uint8_t index = context->id;
        openrig_usb_set_block_parameter(editor_block, index, value);
        snprintf(text, sizeof(text), "%u%%", openrig_ui_percent(value));
        openrig_ui_set_text_if_changed(block_editor_value_label[index], text);
    }
}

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
    lv_obj_add_flag(block_editor_panel, LV_OBJ_FLAG_HIDDEN);
}

static void openrig_ui_create_tuner(lv_obj_t* screen)
{
    lv_obj_t* label;
    lv_meter_scale_t* scale;
    lv_meter_indicator_t* zone;
    lv_coord_t radius = OPENRIG_UI_TUNER_RADIUS;
    lv_coord_t label_y;

    tuner_panel = openrig_ui_box(screen, 0, 0, 800, 480, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(tuner_panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(tuner_panel, openrig_ui_tuner_tapped, LV_EVENT_CLICKED, NULL);

    label = openrig_ui_label(tuner_panel, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 0, 24, 800,
                             LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(label, "TUNER");

    // A -50..+50 cent arc of ticks around a pivot below the note. Ticks between centre and the
    // current pitch light up; the needle rides over the scale.
    tuner_meter = lv_meter_create(tuner_panel);
    lv_obj_remove_style_all(tuner_meter);
    lv_obj_set_size(tuner_meter, 2 * radius, 2 * radius);
    lv_obj_set_pos(tuner_meter, OPENRIG_UI_TUNER_CX - radius, OPENRIG_UI_TUNER_CY - radius);
    lv_obj_set_style_pad_all(tuner_meter, 16, LV_PART_MAIN);
    lv_obj_set_style_text_opa(tuner_meter, LV_OPA_TRANSP, LV_PART_TICKS);
    lv_obj_clear_flag(tuner_meter, LV_OBJ_FLAG_CLICKABLE);
    scale = lv_meter_add_scale(tuner_meter);
    lv_meter_set_scale_ticks(tuner_meter, scale, 41, 3, 18, lv_color_hex(OPENRIG_UI_COLOR_LINE));
    lv_meter_set_scale_major_ticks(tuner_meter, scale, 10, 5, 34, lv_color_hex(OPENRIG_UI_COLOR_ICON_OFF), 10);
    lv_meter_set_scale_range(tuner_meter, scale, -OPENRIG_UI_CENTS_RANGE, OPENRIG_UI_CENTS_RANGE,
                             OPENRIG_UI_TUNER_SWEEP, 270 - (OPENRIG_UI_TUNER_SWEEP / 2));
    zone = lv_meter_add_arc(tuner_meter, scale, 4, lv_color_hex(OPENRIG_UI_COLOR_LINE), 12);
    lv_meter_set_indicator_start_value(tuner_meter, zone, -OPENRIG_UI_CENTS_RANGE);
    lv_meter_set_indicator_end_value(tuner_meter, zone, OPENRIG_UI_CENTS_RANGE);
    zone = lv_meter_add_arc(tuner_meter, scale, 8, lv_color_hex(OPENRIG_UI_COLOR_IN_TUNE), 14);
    lv_meter_set_indicator_start_value(tuner_meter, zone, -OPENRIG_UI_IN_TUNE_CENTS);
    lv_meter_set_indicator_end_value(tuner_meter, zone, OPENRIG_UI_IN_TUNE_CENTS);
    tuner_lit_ticks = lv_meter_add_scale_lines(tuner_meter, scale, lv_color_hex(OPENRIG_UI_COLOR_IN_TUNE),
                                               lv_color_hex(OPENRIG_UI_COLOR_IN_TUNE), false, 0);

    label_y = OPENRIG_UI_TUNER_CY - 168;
    label = openrig_ui_label(tuner_panel, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 116, label_y, 120,
                             LV_TEXT_ALIGN_LEFT);
    lv_label_set_text(label, "-50");
    label = openrig_ui_label(tuner_panel, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 564, label_y, 120,
                             LV_TEXT_ALIGN_RIGHT);
    lv_label_set_text(label, "+50");
    label = openrig_ui_label(tuner_panel, &lv_font_montserrat_14, OPENRIG_UI_COLOR_MUTED, 116, label_y + 26, 120,
                             LV_TEXT_ALIGN_LEFT);
    lv_label_set_text(label, "FLAT");
    label = openrig_ui_label(tuner_panel, &lv_font_montserrat_14, OPENRIG_UI_COLOR_MUTED, 564, label_y + 26, 120,
                             LV_TEXT_ALIGN_RIGHT);
    lv_label_set_text(label, "SHARP");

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

    tuner_cents_label = openrig_ui_label(tuner_panel, &lv_font_montserrat_30, OPENRIG_UI_COLOR_MUTED,
                                         250, 330, 300, LV_TEXT_ALIGN_CENTER);
    // Arrows point the way to tune: right (up) when flat, left (down) when sharp.
    tuner_flat_arrow = openrig_ui_label(tuner_panel, &lv_font_montserrat_48, OPENRIG_UI_COLOR_LINE,
                                        150, 318, 110, LV_TEXT_ALIGN_RIGHT);
    lv_label_set_text(tuner_flat_arrow, LV_SYMBOL_RIGHT LV_SYMBOL_RIGHT);
    tuner_sharp_arrow = openrig_ui_label(tuner_panel, &lv_font_montserrat_48, OPENRIG_UI_COLOR_LINE,
                                         540, 318, 110, LV_TEXT_ALIGN_LEFT);
    lv_label_set_text(tuner_sharp_arrow, LV_SYMBOL_LEFT LV_SYMBOL_LEFT);

    label = openrig_ui_label(tuner_panel, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 0, 430, 800,
                             LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(label, "Press either footswitch or tap the screen to exit");

    tuner_shown_note = 0xFF;
    lv_obj_add_flag(tuner_panel, LV_OBJ_FLAG_HIDDEN);
}

// A rotary knob: value arc with a raised face and the value printed in the middle.
static lv_obj_t* openrig_ui_knob(lv_obj_t* parent, lv_coord_t x, lv_coord_t y, lv_coord_t size,
                                 lv_coord_t width, uint32_t color, lv_obj_t** face)
{
    lv_obj_t* knob = lv_arc_create(parent);

    lv_obj_set_pos(knob, x, y);
    lv_obj_set_size(knob, size, size);
    lv_arc_set_rotation(knob, 135);
    lv_arc_set_bg_angles(knob, 0, 270);
    lv_arc_set_range(knob, 0, 127);
    lv_obj_set_style_bg_opa(knob, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_pad_all(knob, 0, LV_PART_MAIN);
    lv_obj_set_style_arc_width(knob, width, LV_PART_MAIN);
    lv_obj_set_style_arc_color(knob, lv_color_hex(OPENRIG_UI_COLOR_LINE), LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(knob, true, LV_PART_MAIN);
    lv_obj_set_style_arc_width(knob, width, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(knob, lv_color_hex(color), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(knob, true, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(knob, lv_color_hex(OPENRIG_UI_COLOR_TEXT), LV_PART_KNOB);
    lv_obj_set_style_bg_opa(knob, LV_OPA_COVER, LV_PART_KNOB);
    lv_obj_set_style_pad_all(knob, 5, LV_PART_KNOB);
    lv_obj_set_style_border_width(knob, 0, LV_PART_KNOB);
    lv_obj_set_style_shadow_width(knob, 0, LV_PART_KNOB);

    *face = openrig_ui_box(parent, x + width + 8, y + width + 8, size - (2 * (width + 8)),
                           size - (2 * (width + 8)), OPENRIG_UI_COLOR_NAV_ACTIVE, LV_RADIUS_CIRCLE);
    lv_obj_set_style_border_width(*face, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(*face, lv_color_hex(OPENRIG_UI_COLOR_LINE), LV_PART_MAIN);
    return knob;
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
    lv_obj_t* button = openrig_ui_box(parent, x, y, width, height, OPENRIG_UI_COLOR_OFF, 10);
    lv_obj_t* caption = openrig_ui_label(button, font, OPENRIG_UI_COLOR_TEXT, 0,
                                         (height - lv_font_get_line_height(font)) / 2, width,
                                         LV_TEXT_ALIGN_CENTER);

    lv_label_set_text(caption, text);
    lv_obj_set_style_border_width(button, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(button, lv_color_hex(OPENRIG_UI_COLOR_LINE), LV_PART_MAIN);
    lv_obj_set_style_bg_color(button, lv_color_hex(OPENRIG_UI_COLOR_LINE), LV_PART_MAIN | LV_STATE_PRESSED);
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

static void openrig_ui_create_stage(lv_obj_t* screen)
{
    stage_panel = openrig_ui_box(screen, 0, 0, 800, 424, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(stage_panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(stage_panel, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(stage_panel, openrig_ui_stage_gesture, LV_EVENT_GESTURE, NULL);

    skin_card = openrig_ui_box(stage_panel, 16, 14, 276, 116, OPENRIG_UI_COLOR_PANEL, 14);
    lv_obj_add_flag(skin_card, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(skin_card, openrig_ui_skin_event, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(skin_card, openrig_ui_skin_event, LV_EVENT_LONG_PRESSED, NULL);
    skin_image = openrig_ui_icon(skin_card, openrig_icon_large[OPENRIG_ICON_AMP], 0, 0);
    skin_hint_label = openrig_ui_label(skin_card, &lv_font_montserrat_16, OPENRIG_UI_COLOR_MUTED, 0, 84, 276,
                                       LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(skin_hint_label, "Hold to choose a picture");

    preset_number_label = openrig_ui_label(stage_panel, &openrig_font_number, OPENRIG_UI_COLOR_ACCENT, 306, 4, 170,
                                           LV_TEXT_ALIGN_CENTER);
    amp_name_label = openrig_ui_label(stage_panel, &lv_font_montserrat_30, OPENRIG_UI_COLOR_AMP, 486, 46, 300,
                                      LV_TEXT_ALIGN_LEFT);
    lv_obj_set_height(amp_name_label, 80);
    preset_name_label = openrig_ui_label(stage_panel, &openrig_font_name, OPENRIG_UI_COLOR_TEXT, 16, 140,
                                         OPENRIG_UI_STAGE_NAME_WIDTH, LV_TEXT_ALIGN_LEFT);

    // Read-only signal chain: tap targets stay off Stage so nothing changes by accident.
    chain_panel = openrig_ui_box(stage_panel, 0, 232, 800, OPENRIG_UI_CHAIN_HEIGHT, OPENRIG_UI_COLOR_BG, 0);
    chain_line = openrig_ui_box(chain_panel, 0, OPENRIG_UI_CHAIN_HEIGHT / 2, 800, 2, OPENRIG_UI_COLOR_LINE, 1);
    for (uint8_t index = 0; index < OPENRIG_BLOCK_COUNT; index++)
    {
        chain_chip[index] = openrig_ui_box(chain_panel, 0, 0, 50, OPENRIG_UI_CHAIN_HEIGHT, OPENRIG_UI_COLOR_OFF, 12);
        chain_icon[index] = openrig_ui_icon(chain_chip[index], openrig_icon_small[OPENRIG_ICON_UNKNOWN], 0, 0);
        chain_label[index] = openrig_ui_label(chain_chip[index], &lv_font_montserrat_14, OPENRIG_UI_COLOR_TEXT, 0, 0,
                                              50, LV_TEXT_ALIGN_CENTER);
    }
    lv_obj_add_flag(chain_panel, LV_OBJ_FLAG_HIDDEN);
    chain_message_label = openrig_ui_label(stage_panel, &lv_font_montserrat_24, OPENRIG_UI_COLOR_MUTED, 0, 284, 800,
                                           LV_TEXT_ALIGN_CENTER);

    status_label = openrig_ui_label(stage_panel, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 16, 386, 420,
                                    LV_TEXT_ALIGN_LEFT);
    lv_label_set_text(openrig_ui_label(stage_panel, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 444, 386, 340,
                                       LV_TEXT_ALIGN_RIGHT), LV_SYMBOL_LEFT "  swipe  " LV_SYMBOL_RIGHT);

    bt_label = openrig_ui_label(stage_panel, &lv_font_montserrat_24, OPENRIG_UI_COLOR_ICON_OFF, 748, 12, 40,
                                LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(bt_label, LV_SYMBOL_BLUETOOTH);
    bypass_badge = openrig_ui_label(stage_panel, &lv_font_montserrat_20, OPENRIG_UI_COLOR_BG, 486, 14, 110,
                                    LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(bypass_badge, "BYPASS");
    lv_obj_set_style_bg_color(bypass_badge, lv_color_hex(OPENRIG_UI_COLOR_ERR), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(bypass_badge, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(bypass_badge, 6, LV_PART_MAIN);
    lv_obj_add_flag(bypass_badge, LV_OBJ_FLAG_HIDDEN);
}

static void openrig_ui_create_presets(lv_obj_t* screen)
{
    preset_panel = openrig_ui_box(screen, 0, 0, 800, 420, OPENRIG_UI_COLOR_BG, 0);
    for (uint8_t slot = 0; slot < OPENRIG_PRESET_COUNT; slot++)
    {
        uint8_t row = slot / 4;
        uint8_t column = slot % 4;
        lv_coord_t x = 12 + (column * 196);
        lv_coord_t y = 8 + (row * 104);
        char number[8];

        preset_card[slot] = openrig_ui_box(preset_panel, x, y, 188, 98,
                                            OPENRIG_UI_COLOR_EMPTY, 12);
        lv_obj_add_flag(preset_card[slot], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(preset_card[slot], openrig_ui_preset_event, LV_EVENT_CLICKED,
                            &preset_slot_context[slot]);
        snprintf(number, sizeof(number), "%02u", (unsigned)slot + 1);
        preset_number[slot] = openrig_ui_label(preset_card[slot], &lv_font_montserrat_24, OPENRIG_UI_COLOR_MUTED, 10, 8,
                                               40, LV_TEXT_ALIGN_LEFT);
        lv_label_set_text(preset_number[slot], number);
        preset_image[slot] = lv_img_create(preset_card[slot]);
        lv_obj_add_flag(preset_image[slot], LV_OBJ_FLAG_HIDDEN);
        preset_grid_name_label[slot] = openrig_ui_label(preset_card[slot], &lv_font_montserrat_20, OPENRIG_UI_COLOR_TEXT,
                                                        2, 67, 184, LV_TEXT_ALIGN_CENTER);
        preset_slot_context[slot] = slot;
        preset_skin[slot].index = OPENRIG_UI_SKIN_NOT_SHOWN;
    }
}

static void openrig_ui_create_blocks(lv_obj_t* screen)
{
    blocks_panel = openrig_ui_box(screen, 0, 0, 800, 420, OPENRIG_UI_COLOR_BG, 0);
    block_loading_label = openrig_ui_label(blocks_panel, &lv_font_montserrat_24, OPENRIG_UI_COLOR_MUTED,
                                           0, 180, 800, LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(block_loading_label, "Open Blocks to load the current preset");
    for (uint8_t block = 0; block < OPENRIG_BLOCK_COUNT; block++)
    {
        uint8_t row = block / 7;
        uint8_t column = block % 7;
        lv_coord_t x = 8 + (column * 112);
        lv_coord_t y = 10 + (row * 188);

        block_card[block] = openrig_ui_box(blocks_panel, x, y, 108, 178,
                                            OPENRIG_UI_COLOR_OFF, 12);
        lv_obj_add_flag(block_card[block], LV_OBJ_FLAG_CLICKABLE);
        block_context[block].id = block;
        block_context[block].long_pressed = 0;
        lv_obj_add_event_cb(block_card[block], openrig_ui_block_event, LV_EVENT_PRESSED,
                            &block_context[block]);
        lv_obj_add_event_cb(block_card[block], openrig_ui_block_event, LV_EVENT_LONG_PRESSED,
                            &block_context[block]);
        lv_obj_add_event_cb(block_card[block], openrig_ui_block_event, LV_EVENT_CLICKED,
                            &block_context[block]);
        block_icon[block] = openrig_ui_icon(block_card[block], openrig_icon_large[OPENRIG_ICON_UNKNOWN],
                                            (108 - 48) / 2, 16);
        block_model_label[block] = openrig_ui_wrapped_label(block_card[block], &lv_font_montserrat_16,
                                                            OPENRIG_UI_COLOR_TEXT, 6, 118, OPENRIG_UI_BLOCK_NAME_WIDTH,
                                                            LV_TEXT_ALIGN_CENTER);
        block_category_label[block] = openrig_ui_label(block_card[block], &lv_font_montserrat_24,
                                                        OPENRIG_UI_COLOR_TEXT, 0, 78, 108,
                                                        LV_TEXT_ALIGN_CENTER);
    }
    block_hint_label = openrig_ui_label(blocks_panel, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED,
                                        0, 388, 800, LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(block_hint_label, "Tap a block to toggle  |  Hold a block for settings");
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

static void openrig_ui_refresh_swap(void)
{
    uint8_t swapped = openrig_settings_swap_footswitches();
    const char* text = swapped ? "Footswitches\nSWAPPED" : "Footswitches\nNORMAL";

    if (strcmp(lv_label_get_text(swap_label), text) != 0)
    {
        lv_label_set_text(swap_label, text);
        openrig_ui_set_card_style(swap_button, swapped, 0);
    }
}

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
    else if (choice->value[0].name == NULL)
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

static void openrig_ui_create_global(lv_obj_t* screen)
{
    global_panel = openrig_ui_box(screen, 0, 0, 800, 420, OPENRIG_UI_COLOR_BG, 0);
    for (uint8_t page = 0; page < OPENRIG_UI_PEDAL_PAGES; page++)
        global_page[page] = openrig_ui_box(global_panel, 0, 0, 800, 420, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(global_page[1], LV_OBJ_FLAG_HIDDEN);
    for (uint8_t index = 0; index < OPENRIG_UI_GLOBAL_SLIDER_COUNT; index++)
    {
        lv_coord_t size = OPENRIG_UI_GLOBAL_KNOB_SIZE;
        lv_obj_t* card = openrig_ui_box(global_page[0], 20 + (index * 192), 14, 176, 186,
                                        OPENRIG_UI_COLOR_PANEL, 10);
        lv_obj_t* name = openrig_ui_label(card, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED,
                                          8, 10, 160, LV_TEXT_ALIGN_CENTER);
        lv_obj_t* face;

        lv_label_set_text(name, global_slider_def[index].name);
        global_knob[index] = openrig_ui_knob(card, (176 - size) / 2, 46, size, 12, OPENRIG_UI_COLOR_ACCENT,
                                             &face);
        global_value_label[index] = openrig_ui_label(card, &lv_font_montserrat_24, OPENRIG_UI_COLOR_TEXT,
                                                     0, 46 + (size / 2) - 18, 176, LV_TEXT_ALIGN_CENTER);
        lv_label_set_text(global_value_label[index], "--");
        global_unit_label[index] = openrig_ui_label(card, &lv_font_montserrat_14, OPENRIG_UI_COLOR_MUTED,
                                                    0, 46 + (size / 2) + 10, 176, LV_TEXT_ALIGN_CENTER);
        global_slider_context[index].id = index;
        global_slider_context[index].kind = OPENRIG_SLIDER_GLOBAL;
        lv_obj_add_event_cb(global_knob[index], openrig_ui_knob_event, LV_EVENT_VALUE_CHANGED,
                            &global_slider_context[index]);
    }

    for (uint8_t index = 0; index < OPENRIG_UI_GLOBAL_TOGGLE_COUNT; index++)
    {
        lv_obj_t* name;

        global_toggle[index] = openrig_ui_box(global_page[0], 20 + (index * 128), 216, 120, 162,
                                              OPENRIG_UI_COLOR_OFF, 10);
        lv_obj_add_flag(global_toggle[index], LV_OBJ_FLAG_CLICKABLE);
        global_toggle_context[index] = index;
        lv_obj_add_event_cb(global_toggle[index], openrig_ui_toggle_event, LV_EVENT_CLICKED,
                            &global_toggle_context[index]);
        name = openrig_ui_label(global_toggle[index], &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED,
                                4, 20, 112, LV_TEXT_ALIGN_CENTER);
        lv_label_set_long_mode(name, LV_LABEL_LONG_WRAP);
        lv_label_set_text(name, global_toggle_def[index].name);
        global_toggle_state[index] = openrig_ui_label(global_toggle[index], &lv_font_montserrat_20,
                                                      OPENRIG_UI_COLOR_TEXT, 2, 110, 116, LV_TEXT_ALIGN_CENTER);
        lv_label_set_text(global_toggle_state[index], "--");
    }

    openrig_ui_button(global_page[0], 596, 14, 184, 88, &lv_font_montserrat_24, "MORE  " LV_SYMBOL_RIGHT,
                      openrig_ui_page_event, &page_context[1], NULL);
    swap_button = openrig_ui_button(global_page[0], 596, 112, 184, 88, &lv_font_montserrat_20, "", openrig_ui_swap_event,
                                    NULL, &swap_label);
    lv_obj_set_y(swap_label, 20);
    lv_label_set_long_mode(swap_label, LV_LABEL_LONG_WRAP);

    for (uint8_t index = 0; index < OPENRIG_UI_CHOICE_COUNT; index++)
    {
        lv_coord_t x = 20 + ((index % 2) * 384);
        lv_coord_t y = 14 + ((index / 2) * 100);
        lv_obj_t* card = openrig_ui_box(global_page[1], x, y, 376, 90, OPENRIG_UI_COLOR_PANEL, 10);
        lv_obj_t* name = openrig_ui_label(card, &lv_font_montserrat_16, OPENRIG_UI_COLOR_MUTED, 70, 12, 236,
                                          LV_TEXT_ALIGN_CENTER);

        lv_label_set_text(name, choice_def[index].name);
        choice_value_label[index] = openrig_ui_label(card, &lv_font_montserrat_24, OPENRIG_UI_COLOR_TEXT,
                                                     66, 42, 244, LV_TEXT_ALIGN_CENTER);
        lv_label_set_text(choice_value_label[index], "--");
        // low bit: direction
        choice_context[index][0] = (uint8_t)(index << 1);
        choice_context[index][1] = (uint8_t)((index << 1) | 1);
        openrig_ui_button(card, 8, 12, 54, 66, &lv_font_montserrat_24, LV_SYMBOL_LEFT,
                          openrig_ui_choice_event, &choice_context[index][0], NULL);
        openrig_ui_button(card, 314, 12, 54, 66, &lv_font_montserrat_24, LV_SYMBOL_RIGHT,
                          openrig_ui_choice_event, &choice_context[index][1], NULL);
    }
    openrig_ui_button(global_page[1], 404, 314, 376, 90, &lv_font_montserrat_24, LV_SYMBOL_LEFT "  BACK",
                      openrig_ui_page_event, &page_context[0], NULL);
}

static void openrig_ui_create_tone(lv_obj_t* screen)
{
    lv_coord_t size = 142;
    static uint8_t bypass_context;

    tone_panel = openrig_ui_box(screen, 0, 0, 800, 420, OPENRIG_UI_COLOR_BG, 0);
    tone_preset_label = openrig_ui_label(tone_panel, &lv_font_montserrat_36, OPENRIG_UI_COLOR_TEXT, 16, 22, 570,
                                         LV_TEXT_ALIGN_LEFT);

    for (uint8_t index = 0; index < OPENRIG_UI_TONE_KNOB_COUNT; index++)
    {
        lv_obj_t* card = openrig_ui_box(tone_panel, 8 + (index * 158), 92, 152, 284, OPENRIG_UI_COLOR_PANEL, 10);
        lv_obj_t* name = openrig_ui_label(card, &lv_font_montserrat_30, OPENRIG_UI_COLOR_TEXT, 0, 24, 152,
                                          LV_TEXT_ALIGN_CENTER);
        lv_obj_t* face;

        lv_label_set_text(name, tone_knob_def[index].name);
        tone_knob[index] = openrig_ui_knob(card, (152 - size) / 2, 96, size, 15, OPENRIG_UI_COLOR_ACCENT, &face);
        tone_value_label[index] = openrig_ui_label(card, &lv_font_montserrat_30, OPENRIG_UI_COLOR_TEXT, 0,
                                                   96 + (size / 2) - 17, 152, LV_TEXT_ALIGN_CENTER);
        tone_context[index].id = index;
        tone_context[index].kind = OPENRIG_SLIDER_TONE;
        lv_obj_add_event_cb(tone_knob[index], openrig_ui_knob_event, LV_EVENT_VALUE_CHANGED, &tone_context[index]);
    }

    // index of Bypass in global_toggle_def
    bypass_context = 0;
    tone_bypass = openrig_ui_button(tone_panel, 598, 12, 194, 68, &lv_font_montserrat_24, "--",
                                    openrig_ui_toggle_event, &bypass_context, &tone_bypass_label);

    lv_label_set_text(openrig_ui_label(tone_panel, &lv_font_montserrat_16, OPENRIG_UI_COLOR_MUTED, 0, 390, 800,
                                       LV_TEXT_ALIGN_CENTER),
                      "Changes are kept in the preset when auto-save is on in OpenRig");
}

static void openrig_ui_loop_tap_event(lv_event_t* event)
{
    const OpenRigSliderContext* context = lv_event_get_user_data(event);
    openrig_usb_looper(OPENRIG_LOOPER_TAP, context->id, 0);
}

static void openrig_ui_loop_clear_event(lv_event_t* event)
{
    const OpenRigSliderContext* context = lv_event_get_user_data(event);
    openrig_usb_looper(OPENRIG_LOOPER_CLEAR, context->id, 0);
}

static void openrig_ui_loop_stop_event(lv_event_t* event)
{
    (void)event;
    openrig_usb_looper(OPENRIG_LOOPER_STOP_ALL, 0, 0);
}

static void openrig_ui_create_looper(lv_obj_t* screen)
{
    looper_panel = openrig_ui_box(screen, 0, 0, 800, 420, OPENRIG_UI_COLOR_BG, 0);

    for (uint8_t loop = 0; loop < OPENRIG_LOOP_COUNT; loop++)
    {
        lv_coord_t size = 104;
        lv_obj_t* card = openrig_ui_box(looper_panel, 20 + (loop * 257), 14, 246, 326, OPENRIG_UI_COLOR_PANEL, 12);
        lv_obj_t* clear;
        lv_obj_t* face;

        looper_card[loop] = card;
        looper_context[loop].id = loop;
        looper_context[loop].kind = OPENRIG_SLIDER_LOOP;
        lv_obj_set_style_border_width(card, 2, LV_PART_MAIN);
        lv_obj_set_style_border_color(card, lv_color_hex(OPENRIG_UI_COLOR_PANEL), LV_PART_MAIN);

        lv_label_set_text_fmt(openrig_ui_label(card, &lv_font_montserrat_24, OPENRIG_UI_COLOR_TEXT, 14, 12, 100,
                                               LV_TEXT_ALIGN_LEFT), "LOOP %u", (unsigned)loop + 1);
        looper_time_label[loop] = openrig_ui_label(card, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 130, 14, 100,
                                                   LV_TEXT_ALIGN_RIGHT);
        looper_state_label[loop] = openrig_ui_label(card, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 14, 44, 200,
                                                    LV_TEXT_ALIGN_LEFT);
        looper_tap[loop] = openrig_ui_button(card, 14, 78, 214, 108, &lv_font_montserrat_30, "RECORD",
                                             openrig_ui_loop_tap_event, &looper_context[loop],
                                             &looper_tap_label[loop]);
        looper_knob[loop] = openrig_ui_knob(card, 14, 204, size, 10, OPENRIG_UI_COLOR_ACCENT, &face);
        looper_level_label[loop] = openrig_ui_label(card, &lv_font_montserrat_20, OPENRIG_UI_COLOR_TEXT, 14,
                                                    204 + (size / 2) - 12, size, LV_TEXT_ALIGN_CENTER);
        lv_obj_add_event_cb(looper_knob[loop], openrig_ui_knob_event, LV_EVENT_VALUE_CHANGED, &looper_context[loop]);

        // held, so that a loop is not lost to a stray touch
        clear = openrig_ui_button(card, 132, 214, 96, 84, &lv_font_montserrat_16, LV_SYMBOL_TRASH "\nHOLD",
                                  openrig_ui_ignore_event, NULL, NULL);
        lv_obj_set_y(lv_obj_get_child(clear, 0), 22);
        lv_obj_add_event_cb(clear, openrig_ui_loop_clear_event, LV_EVENT_LONG_PRESSED, &looper_context[loop]);
    }

    looper_memory_label = openrig_ui_label(looper_panel, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 24, 368, 300,
                                           LV_TEXT_ALIGN_LEFT);
    looper_stop_all = openrig_ui_button(looper_panel, 534, 350, 246, 60, &lv_font_montserrat_24,
                                        LV_SYMBOL_STOP "  STOP ALL", openrig_ui_loop_stop_event, NULL, NULL);
    looper_message_label = openrig_ui_label(looper_panel, &lv_font_montserrat_24, OPENRIG_UI_COLOR_MUTED, 0, 190, 800,
                                            LV_TEXT_ALIGN_CENTER);
}

static void openrig_ui_create_block_editor(lv_obj_t* screen)
{
    lv_obj_t* back;
    lv_obj_t* back_label;

    block_editor_panel = openrig_ui_box(screen, 24, 24, 752, 370, OPENRIG_UI_COLOR_BG, 16);
    lv_obj_set_style_border_width(block_editor_panel, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(block_editor_panel, lv_color_hex(OPENRIG_UI_COLOR_ACCENT), LV_PART_MAIN);
    block_editor_icon = openrig_ui_icon(block_editor_panel, openrig_icon_large[OPENRIG_ICON_UNKNOWN], 18, 10);
    block_editor_title = openrig_ui_label(block_editor_panel, &lv_font_montserrat_24, OPENRIG_UI_COLOR_TEXT,
                                          80, 22, 520, LV_TEXT_ALIGN_LEFT);
    back = openrig_ui_box(block_editor_panel, 620, 12, 108, 48, OPENRIG_UI_COLOR_PANEL, 8);
    lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(back, openrig_ui_editor_back_event, LV_EVENT_CLICKED, NULL);
    back_label = openrig_ui_label(back, &lv_font_montserrat_20, OPENRIG_UI_COLOR_ACCENT,
                                  0, 12, 108, LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(back_label, "BACK");

    for (uint8_t index = 0; index < OPENRIG_BLOCK_PARAMETER_COUNT; index++)
    {
        lv_coord_t size = OPENRIG_UI_KNOB_SIZE;
        lv_coord_t x = 18 + (index * 182);
        lv_coord_t knob_y = 60;

        block_editor_card[index] = openrig_ui_box(block_editor_panel, x, 92, 170, 232,
                                                  OPENRIG_UI_COLOR_PANEL, 10);
        block_editor_parameter_label[index] =
            openrig_ui_label(block_editor_card[index], &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED,
                             8, 16, 154, LV_TEXT_ALIGN_CENTER);
        block_editor_knob[index] = openrig_ui_knob(block_editor_card[index], (170 - size) / 2, knob_y, size,
                                                   14, OPENRIG_UI_COLOR_ACCENT, &block_editor_face[index]);
        block_editor_value_label[index] =
            openrig_ui_label(block_editor_card[index], &lv_font_montserrat_30, OPENRIG_UI_COLOR_TEXT,
                             0, knob_y + (size / 2) - 17, 170, LV_TEXT_ALIGN_CENTER);
        editor_slider_context[index].id = index;
        editor_slider_context[index].kind = OPENRIG_SLIDER_BLOCK;
        lv_obj_add_event_cb(block_editor_knob[index], openrig_ui_knob_event,
                            LV_EVENT_VALUE_CHANGED, &editor_slider_context[index]);
    }
    lv_obj_add_flag(block_editor_panel, LV_OBJ_FLAG_HIDDEN);
}

static void openrig_ui_show_picker_page(uint8_t page)
{
    uint8_t count = openrig_skins_count();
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
    openrig_ui_show_picker_page((current < openrig_skins_count()) ? (current / OPENRIG_UI_PICKER_CARDS) : 0);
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
    uint8_t pages = (uint8_t)((openrig_skins_count() + OPENRIG_UI_PICKER_CARDS - 1) / OPENRIG_UI_PICKER_CARDS);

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
    picker_title = openrig_ui_label(picker_panel, &lv_font_montserrat_30, OPENRIG_UI_COLOR_TEXT, 20, 16, 600,
                                    LV_TEXT_ALIGN_LEFT);
    openrig_ui_button(picker_panel, 630, 8, 150, 52, &lv_font_montserrat_24, "BACK", openrig_ui_picker_back_event, NULL,
                      NULL);

    for (uint8_t card = 0; card < OPENRIG_UI_PICKER_CARDS; card++)
    {
        picker_card[card] = openrig_ui_box(picker_panel, 20 + ((card % 3) * 256), 70 + ((card / 3) * 112), 248, 104,
                                           OPENRIG_UI_COLOR_OFF, 10);
        picker_image[card] = lv_img_create(picker_card[card]);
        card_context[card] = card;
        lv_obj_add_flag(picker_card[card], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(picker_card[card], openrig_ui_picker_card_event, LV_EVENT_CLICKED, &card_context[card]);
    }

    openrig_ui_button(picker_panel, 20, 412, 150, 60, &lv_font_montserrat_24, LV_SYMBOL_LEFT,
                      openrig_ui_picker_page_event, &turn_context[0], NULL);
    openrig_ui_button(picker_panel, 180, 412, 170, 60, &lv_font_montserrat_20, "NO PICTURE",
                      openrig_ui_picker_none_event, NULL, NULL);
    picker_page_label = openrig_ui_label(picker_panel, &lv_font_montserrat_24, OPENRIG_UI_COLOR_MUTED, 360, 428, 260,
                                         LV_TEXT_ALIGN_CENTER);
    openrig_ui_button(picker_panel, 630, 412, 150, 60, &lv_font_montserrat_24, LV_SYMBOL_RIGHT,
                      openrig_ui_picker_page_event, &turn_context[1], NULL);
    lv_obj_add_flag(picker_panel, LV_OBJ_FLAG_HIDDEN);
}

static void openrig_ui_create_navigation(lv_obj_t* screen)
{
    for (uint8_t index = 0; index < OPENRIG_UI_VIEW_COUNT; index++)
    {
        lv_coord_t x = 10 + (index * 131);
        nav_button[index] = openrig_ui_box(screen, x, 426, 125, 50, OPENRIG_UI_COLOR_PANEL, 10);
        lv_obj_set_style_border_side(nav_button[index], LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
        lv_obj_set_style_border_color(nav_button[index], lv_color_hex(OPENRIG_UI_COLOR_ACCENT), LV_PART_MAIN);
        lv_obj_add_flag(nav_button[index], LV_OBJ_FLAG_CLICKABLE);
        view_context[index] = (enum OpenRigView)index;
        lv_obj_add_event_cb(nav_button[index], openrig_ui_nav_event, LV_EVENT_CLICKED,
                            &view_context[index]);
        nav_label[index] = openrig_ui_label(nav_button[index], &lv_font_montserrat_20,
                                             OPENRIG_UI_COLOR_MUTED, 0, 13, 125,
                                             LV_TEXT_ALIGN_CENTER);
        lv_label_set_text(nav_label[index], view_name[index]);
    }
}

void openrig_ui_init(void)
{
    lv_obj_t* screen = lv_obj_create(NULL);

    openrig_skins_init();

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
    openrig_ui_create_navigation(screen);
    openrig_ui_create_picker(screen);
    openrig_ui_create_tuner(screen);

    lv_scr_load(screen);
    memset(&shown, 0, sizeof(shown));
    shown_valid = 0;
    current_view = 0xFF;
    openrig_ui_show_view(OPENRIG_VIEW_STAGE);
    initialized = 1;
}

static void openrig_ui_status_text(const OpenRigStatus* status, char* text, size_t size)
{
    if (!status->connected)
        snprintf(text, size, "Waiting for pedal");
    else if (status->hello_status == OPENRIG_HELLO_OK)
        snprintf(text, size, "OpenRig %u.%u.%u", status->firmware_major,
                 status->firmware_minor, status->firmware_patch);
    else if (status->hello_status == OPENRIG_HELLO_INCOMPATIBLE)
        snprintf(text, size, "Incompatible OpenRig protocol");
    else if (status->hello_status == OPENRIG_HELLO_TIMEOUT)
        snprintf(text, size, "No reply - update OpenRig firmware");
    else
        snprintf(text, size, "Connecting...");
}

static void openrig_ui_refresh_chain(const OpenRigStatus* status, uint8_t ready)
{
    static uint8_t chain_shown_count = 0xFF;
    static uint8_t chain_shown_id[OPENRIG_BLOCK_COUNT];
    static uint8_t chain_shown_category[OPENRIG_BLOCK_COUNT];
    uint8_t active_id[OPENRIG_BLOCK_COUNT];
    uint8_t count = 0;
    uint8_t changed;
    uint8_t large;
    lv_coord_t width;
    lv_coord_t step;
    lv_coord_t x;

    if (!(ready && status->blocks_known))
    {
        chain_shown_count = 0xFF;
        if (!lv_obj_has_flag(chain_panel, LV_OBJ_FLAG_HIDDEN))
            lv_obj_add_flag(chain_panel, LV_OBJ_FLAG_HIDDEN);
        openrig_ui_set_text_if_changed(chain_message_label, ready ? "Loading signal chain..." : "");
        return;
    }

    // Stage shows only enabled blocks, in signal-chain order.
    for (uint8_t index = 0; index < OPENRIG_BLOCK_COUNT; index++)
    {
        uint8_t id = status->chain_order[index];
        if (status->block[id].flags & 1U)
            active_id[count++] = id;
    }

    changed = (count != chain_shown_count);
    for (uint8_t index = 0; !changed && (index < count); index++)
        changed = (active_id[index] != chain_shown_id[index]) ||
                  (status->block[active_id[index]].category != chain_shown_category[index]);
    if (!changed)
        return;

    chain_shown_count = count;
    if (count == 0)
    {
        if (!lv_obj_has_flag(chain_panel, LV_OBJ_FLAG_HIDDEN))
            lv_obj_add_flag(chain_panel, LV_OBJ_FLAG_HIDDEN);
        openrig_ui_set_text_if_changed(chain_message_label, "All blocks bypassed");
        return;
    }
    if (lv_obj_has_flag(chain_panel, LV_OBJ_FLAG_HIDDEN))
        lv_obj_clear_flag(chain_panel, LV_OBJ_FLAG_HIDDEN);
    openrig_ui_set_text_if_changed(chain_message_label, "");

    // Fixed chip sizes keep the strip stable; fewer blocks get wider chips so labels fit.
    large = count <= OPENRIG_UI_CHAIN_LARGE_MAX;
    width = large ? 88 : ((count <= OPENRIG_UI_CHAIN_MEDIUM_MAX) ? 64 : 50);
    step = large ? 96 : ((count <= OPENRIG_UI_CHAIN_MEDIUM_MAX) ? 70 : 55);
    x = (800 - ((count - 1) * step) - width) / 2;
    lv_obj_set_x(chain_line, x);
    lv_obj_set_width(chain_line, ((count - 1) * step) + width);

    for (uint8_t index = 0; index < OPENRIG_BLOCK_COUNT; index++)
    {
        const OpenRigCategoryStyle* style;

        if (index >= count)
        {
            lv_obj_add_flag(chain_chip[index], LV_OBJ_FLAG_HIDDEN);
            continue;
        }
        chain_shown_id[index] = active_id[index];
        chain_shown_category[index] = status->block[active_id[index]].category;
        style = openrig_ui_category(chain_shown_category[index]);
        lv_obj_clear_flag(chain_chip[index], LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_x(chain_chip[index], x + (index * step));
        lv_obj_set_width(chain_chip[index], width);
        lv_obj_set_pos(chain_icon[index], (width - (large ? 48 : 32)) / 2, large ? 22 : 30);
        lv_obj_set_y(chain_label[index], large ? 90 : 84);
        lv_obj_set_style_text_font(chain_label[index], large ? &lv_font_montserrat_20 : &lv_font_montserrat_14,
                                   LV_PART_MAIN);
        lv_obj_set_width(chain_label[index], width);
        lv_img_set_src(chain_icon[index], large ? openrig_icon_large[style->icon] : openrig_icon_small[style->icon]);
        openrig_ui_style_block(chain_chip[index], chain_icon[index], style, 1);
        lv_label_set_text(chain_label[index], style->short_name);
        lv_obj_set_style_text_color(chain_label[index], lv_color_hex(OPENRIG_UI_COLOR_TEXT), LV_PART_MAIN);
    }
}

static void openrig_ui_refresh_stage(const OpenRigStatus* status)
{
    char text[64];
    uint8_t ready = status->connected && (status->hello_status == OPENRIG_HELLO_OK);

    if (!shown_valid || (status->connected != shown.connected) ||
        (status->hello_status != shown.hello_status) ||
        (status->firmware_patch != shown.firmware_patch))
    {
        char status_text[56];
        openrig_ui_status_text(status, status_text, sizeof(status_text));
        snprintf(text, sizeof(text), LV_SYMBOL_USB "  %s", status_text);
        lv_label_set_text(status_label, text);
        lv_obj_set_style_text_color(status_label,
                                    lv_color_hex(ready ? OPENRIG_UI_COLOR_IN_TUNE : OPENRIG_UI_COLOR_MUTED),
                                    LV_PART_MAIN);
    }

    if (!shown_valid || (ready != (shown.connected && (shown.hello_status == OPENRIG_HELLO_OK))) ||
        (status->active_slot != shown.active_slot))
    {
        if (ready)
            snprintf(text, sizeof(text), "%u", (unsigned)status->active_slot + 1);
        else
            snprintf(text, sizeof(text), "--");
        lv_label_set_text(preset_number_label, text);
    }

    if (!shown_valid || (ready != (shown.connected && (shown.hello_status == OPENRIG_HELLO_OK))) ||
        (status->presets_known != shown.presets_known) ||
        (strncmp(status->preset_name, shown.preset_name, sizeof(shown.preset_name)) != 0))
    {
        const char* name = "";
        if (ready && (status->preset_name[0] != 0))
            name = status->preset_name;
        else if (ready && status->presets_known)
            name = "(unnamed)";
        {
            // only a name of very wide letters does not fit in the large font
            lv_coord_t wide = lv_txt_get_width(name, strlen(name), &openrig_font_name, 0, LV_TEXT_FLAG_NONE);
            uint8_t fits = wide <= OPENRIG_UI_STAGE_NAME_WIDTH;

            lv_obj_set_style_text_font(preset_name_label, fits ? &openrig_font_name : &lv_font_montserrat_40,
                                       LV_PART_MAIN);
            lv_obj_set_y(preset_name_label, fits ? 140 : 156);
            lv_label_set_text(preset_name_label, name);
        }
    }

    openrig_ui_refresh_chain(status, ready);
}

// With a picture the name is one line under it, otherwise it has the card for itself
static void openrig_ui_set_preset_name(uint8_t slot, const char* name)
{
    uint8_t picture = !lv_obj_has_flag(preset_image[slot], LV_OBJ_FLAG_HIDDEN);
    uint8_t wide = lv_txt_get_width(name, strlen(name), &lv_font_montserrat_20, 0, LV_TEXT_FLAG_NONE) > 182;

    lv_obj_set_style_text_font(preset_grid_name_label[slot],
                               (picture && wide) ? &lv_font_montserrat_16 : &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_y(preset_grid_name_label[slot], picture ? (wide ? 70 : 67) : (wide ? 40 : 50));
    lv_obj_set_height(preset_grid_name_label[slot], (picture || !wide) ? 24 : 50);
    lv_label_set_text(preset_grid_name_label[slot], name);
}

static void openrig_ui_refresh_skins(const OpenRigStatus* status, uint8_t ready)
{
    static uint8_t stage_shown = OPENRIG_UI_SKIN_NOT_SHOWN;
    static uint8_t preset_shown[OPENRIG_PRESET_COUNT];
    static uint8_t started;
    uint8_t index = ready ? openrig_settings_skin(status->active_slot) : OPENRIG_SKIN_NONE;

    if (!started)
        memset(preset_shown, OPENRIG_UI_SKIN_NOT_SHOWN, sizeof(preset_shown));
    started = 1;

    if (index != stage_shown)
    {
        uint8_t picture = openrig_skin_load(&stage_skin, index, 260, 104);

        stage_shown = index;
        lv_img_set_src(skin_image, picture ? &stage_skin.image : openrig_icon_large[OPENRIG_ICON_AMP]);
        lv_obj_set_style_img_recolor_opa(skin_image, picture ? LV_OPA_TRANSP : LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_align(skin_image, LV_ALIGN_CENTER, 0, picture ? 0 : -14);
        openrig_ui_set_hidden(skin_hint_label, picture);
        lv_obj_invalidate(skin_card);
    }

    for (uint8_t slot = 0; slot < OPENRIG_PRESET_COUNT; slot++)
    {
        uint8_t filled = ready && status->presets_known && (status->preset[slot].flags & 1U);
        uint8_t picture;

        index = filled ? openrig_settings_skin(slot) : OPENRIG_SKIN_NONE;
        if (index == preset_shown[slot])
            continue;
        preset_shown[slot] = index;
        picture = openrig_skin_load(&preset_skin[slot], index, 136, 54);
        if (picture)
        {
            lv_img_set_src(preset_image[slot], &preset_skin[slot].image);
            lv_obj_align(preset_image[slot], LV_ALIGN_TOP_MID, 20, 8 + ((54 - preset_skin[slot].image.header.h) / 2));
        }
        openrig_ui_set_hidden(preset_image[slot], !picture);
        openrig_ui_set_preset_name(slot, !filled ? "" :
                                   (status->preset[slot].name[0] ? status->preset[slot].name : "(unnamed)"));
        lv_obj_invalidate(preset_card[slot]);
    }
}

static void openrig_ui_refresh_presets(const OpenRigStatus* status)
{
    for (uint8_t slot = 0; slot < OPENRIG_PRESET_COUNT; slot++)
    {
        uint8_t filled = status->presets_known && ((status->preset[slot].flags & 1U) != 0);
        uint8_t active = slot == status->active_slot;
        uint8_t was_filled = shown_valid && shown.presets_known &&
                             ((shown.preset[slot].flags & 1U) != 0);
        uint8_t was_active = shown_valid && (slot == shown.active_slot);

        if (!shown_valid || (filled != was_filled) || (active != was_active))
            openrig_ui_set_card_style(preset_card[slot], active && filled, !filled);

        if (!shown_valid || (filled != was_filled) ||
            (strncmp(status->preset[slot].name, shown.preset[slot].name,
                      OPENRIG_PRESET_NAME_LENGTH) != 0))
        {
            openrig_ui_set_preset_name(slot, !filled ? "" :
                                       (status->preset[slot].name[0] ? status->preset[slot].name : "(unnamed)"));
        }
    }
}

static void openrig_ui_refresh_blocks(const OpenRigStatus* status)
{
    if (!status->blocks_known)
    {
        const char* message = status->connected ? "Loading blocks..." :
                              "Connect ToneX One to load blocks";
        if (lv_obj_has_flag(block_loading_label, LV_OBJ_FLAG_HIDDEN))
            lv_obj_clear_flag(block_loading_label, LV_OBJ_FLAG_HIDDEN);
        openrig_ui_set_text_if_changed(block_loading_label, message);
        lv_obj_add_flag(block_hint_label, LV_OBJ_FLAG_HIDDEN);
        for (uint8_t index = 0; index < OPENRIG_BLOCK_COUNT; index++)
            lv_obj_add_flag(block_card[index], LV_OBJ_FLAG_HIDDEN);
        return;
    }

    if (!lv_obj_has_flag(block_loading_label, LV_OBJ_FLAG_HIDDEN))
        lv_obj_add_flag(block_loading_label, LV_OBJ_FLAG_HIDDEN);
    if (lv_obj_has_flag(block_hint_label, LV_OBJ_FLAG_HIDDEN))
        lv_obj_clear_flag(block_hint_label, LV_OBJ_FLAG_HIDDEN);

    for (uint8_t index = 0; index < OPENRIG_BLOCK_COUNT; index++)
    {
        uint8_t id = status->chain_order[index];
        const OpenRigBlock* block = &status->block[id];
        uint8_t was_known = shown_valid && shown.blocks_known;
        const OpenRigBlock* old = &shown.block[shown.chain_order[index]];
        uint8_t changed = !was_known || (id != shown.chain_order[index]) ||
                          (block->category != old->category) || (block->model != old->model);
        uint8_t active = (block->flags & 1U) != 0;
        uint8_t was_active = !changed && ((old->flags & 1U) != 0);
        const OpenRigCategoryStyle* style = openrig_ui_category(block->category);

        if (lv_obj_has_flag(block_card[index], LV_OBJ_FLAG_HIDDEN))
            lv_obj_clear_flag(block_card[index], LV_OBJ_FLAG_HIDDEN);

        if (changed)
        {
            const OpenRigCatalogModel* model = openrig_catalog_find_model(block->category, block->model);
            char text[32];

            if (model != NULL)
                snprintf(text, sizeof(text), "%s", model->name);
            else
                snprintf(text, sizeof(text), "Model %u", block->model);
            lv_img_set_src(block_icon[index], openrig_icon_large[style->icon]);
            openrig_ui_set_wrapped_text(block_model_label[index], &lv_font_montserrat_16,
                                        OPENRIG_UI_BLOCK_NAME_WIDTH, text);
            lv_label_set_text(block_category_label[index], style->short_name);
        }
        if (changed || (active != was_active))
        {
            openrig_ui_style_block(block_card[index], block_icon[index], style, active);
            lv_obj_set_style_text_color(block_category_label[index], lv_color_hex(active ? OPENRIG_UI_COLOR_TEXT : OPENRIG_UI_COLOR_MUTED),
                                        LV_PART_MAIN);
            lv_obj_set_style_text_color(block_model_label[index],
                                        lv_color_hex(active ? OPENRIG_UI_COLOR_TEXT : OPENRIG_UI_COLOR_MUTED),
                                        LV_PART_MAIN);
        }
    }
}

static void openrig_ui_refresh_global(const OpenRigStatus* status)
{
    char text[40];

    for (uint8_t index = 0; index < OPENRIG_UI_GLOBAL_SLIDER_COUNT; index++)
    {
        uint8_t parameter = global_slider_def[index].parameter;
        uint8_t value = status->parameters[parameter];
        const char* unit = "";

        if (status->parameters_known && status->parameter_valid[parameter])
        {
            lv_obj_clear_state(global_knob[index], LV_STATE_DISABLED);
            if (!lv_obj_has_state(global_knob[index], LV_STATE_PRESSED) &&
                (lv_arc_get_value(global_knob[index]) != value))
            {
                ui_updating = 1;
                lv_arc_set_value(global_knob[index], value);
                ui_updating = 0;
            }
            openrig_ui_format_global(text, sizeof(text), &unit, index, value);
        }
        else
        {
            lv_obj_add_state(global_knob[index], LV_STATE_DISABLED);
            // Older OpenRig firmware omits newer settings such as the limiter.
            snprintf(text, sizeof(text), "%s", status->parameters_known ? "N/A" : "--");
        }
        openrig_ui_set_text_if_changed(global_value_label[index], text);
        openrig_ui_set_text_if_changed(global_unit_label[index], unit);
    }

    for (uint8_t index = 0; index < OPENRIG_UI_GLOBAL_TOGGLE_COUNT; index++)
    {
        const OpenRigGlobalToggle* def = &global_toggle_def[index];
        uint8_t known = status->parameters_known && status->parameter_valid[def->parameter];
        uint8_t on = known && (status->parameters[def->parameter] >= 64);
        uint8_t was_known = shown_valid && shown.parameters_known &&
                            shown.parameter_valid[def->parameter];
        uint8_t was_on = was_known && (shown.parameters[def->parameter] >= 64);

        if (known)
        {
            lv_obj_clear_state(global_toggle[index], LV_STATE_DISABLED);
            openrig_ui_set_text_if_changed(global_toggle_state[index], on ? def->on_text : def->off_text);
        }
        else
        {
            lv_obj_add_state(global_toggle[index], LV_STATE_DISABLED);
            openrig_ui_set_text_if_changed(global_toggle_state[index],
                                           status->parameters_known ? "N/A" : "--");
        }
        if (!shown_valid || (on != was_on) || (known != was_known))
            openrig_ui_set_card_style(global_toggle[index], on, !known);
    }
}

static void openrig_ui_refresh_block_editor(const OpenRigStatus* status)
{
    const OpenRigBlock* block;
    const OpenRigCatalogModel* model;
    char text[64];

    if (!status->blocks_known)
    {
        lv_obj_add_flag(block_editor_panel, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    if (lv_obj_has_flag(block_editor_panel, LV_OBJ_FLAG_HIDDEN))
        return;

    block = &status->block[editor_block];
    model = openrig_catalog_find_model(block->category, block->model);
    if (model != NULL)
        snprintf(text, sizeof(text), "%s  -  %s", openrig_catalog_block_slot(editor_block), model->name);
    else
        snprintf(text, sizeof(text), "%s  -  %s %u",
                 openrig_catalog_block_slot(editor_block),
                 openrig_catalog_category_name(block->category), block->model);
    openrig_ui_set_text_if_changed(block_editor_title, text);

    {
        const OpenRigCategoryStyle* style = openrig_ui_category(block->category);
        lv_color_t accent = lv_color_hex(style->color);

        if (lv_img_get_src(block_editor_icon) != openrig_icon_large[style->icon])
            lv_img_set_src(block_editor_icon, openrig_icon_large[style->icon]);
        if (lv_color_to32(lv_obj_get_style_img_recolor(block_editor_icon, LV_PART_MAIN)) !=
            lv_color_to32(accent))
        {
            lv_obj_set_style_img_recolor(block_editor_icon, accent, LV_PART_MAIN);
            lv_obj_set_style_border_color(block_editor_panel, accent, LV_PART_MAIN);
            for (uint8_t index = 0; index < OPENRIG_BLOCK_PARAMETER_COUNT; index++)
                lv_obj_set_style_arc_color(block_editor_knob[index], accent, LV_PART_INDICATOR);
        }
    }

    for (uint8_t index = 0; index < OPENRIG_BLOCK_PARAMETER_COUNT; index++)
    {
        const char* name;
        uint8_t used = model == NULL || ((model->parameter_used_mask & (1U << index)) != 0);
        if (model != NULL)
            name = model->parameter[index];
        else
        {
            snprintf(editor_parameter_name[index], sizeof(editor_parameter_name[index]),
                     "Param %u", (unsigned)index + 1);
            name = editor_parameter_name[index];
        }

        if (!used)
        {
            if (!lv_obj_has_flag(block_editor_knob[index], LV_OBJ_FLAG_HIDDEN))
            {
                lv_obj_add_flag(block_editor_knob[index], LV_OBJ_FLAG_HIDDEN);
                lv_obj_add_flag(block_editor_face[index], LV_OBJ_FLAG_HIDDEN);
                lv_obj_set_style_bg_color(block_editor_card[index], lv_color_hex(OPENRIG_UI_COLOR_EMPTY),
                                          LV_PART_MAIN);
            }
            openrig_ui_set_text_if_changed(block_editor_parameter_label[index], "");
            openrig_ui_set_text_if_changed(block_editor_value_label[index], "");
            continue;
        }

        if (lv_obj_has_flag(block_editor_knob[index], LV_OBJ_FLAG_HIDDEN))
        {
            lv_obj_clear_flag(block_editor_knob[index], LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(block_editor_face[index], LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_style_bg_color(block_editor_card[index], lv_color_hex(OPENRIG_UI_COLOR_PANEL),
                                      LV_PART_MAIN);
        }
        // Leave the knob alone while it is being turned so pedal echoes cannot fight the finger.
        if (!lv_obj_has_state(block_editor_knob[index], LV_STATE_PRESSED) &&
            (lv_arc_get_value(block_editor_knob[index]) != block->parameter[index]))
        {
            ui_updating = 1;
            lv_arc_set_value(block_editor_knob[index], block->parameter[index]);
            ui_updating = 0;
        }
        openrig_ui_set_text_if_changed(block_editor_parameter_label[index], name);
        if (!lv_obj_has_state(block_editor_knob[index], LV_STATE_PRESSED))
        {
            snprintf(text, sizeof(text), "%u%%", openrig_ui_percent(block->parameter[index]));
            openrig_ui_set_text_if_changed(block_editor_value_label[index], text);
        }
    }
}

static uint32_t openrig_ui_tuner_color(int cents)
{
    if (abs(cents) <= OPENRIG_UI_IN_TUNE_CENTS)
        return OPENRIG_UI_COLOR_IN_TUNE;
    return (abs(cents) <= OPENRIG_UI_CLOSE_CENTS) ? OPENRIG_UI_COLOR_WARN : OPENRIG_UI_COLOR_ERR;
}

static void openrig_ui_place_needle(int16_t cents_x16)
{
    // One degree of sweep per cent; lv_trigo uses whole degrees, so interpolate for smoothness.
    int32_t tenths = ((int32_t)cents_x16 * OPENRIG_UI_TUNER_SWEEP * 10) / (2 * OPENRIG_UI_CENTS_RANGE * 16);
    int16_t angle = (int16_t)(tenths / 10);
    int32_t frac = tenths % 10;
    int32_t sine;
    int32_t cosine;

    if (frac < 0)
    {
        angle--;
        frac += 10;
    }
    sine = (lv_trigo_sin(angle) * (10 - frac) + lv_trigo_sin(angle + 1) * frac) / 10;
    cosine = (lv_trigo_cos(angle) * (10 - frac) + lv_trigo_cos(angle + 1) * frac) / 10;
    tuner_needle_points[0].x = OPENRIG_UI_TUNER_CX + (lv_coord_t)((OPENRIG_UI_TUNER_NEEDLE_IN * sine) / 32767);
    tuner_needle_points[0].y = OPENRIG_UI_TUNER_CY - (lv_coord_t)((OPENRIG_UI_TUNER_NEEDLE_IN * cosine) / 32767);
    tuner_needle_points[1].x = OPENRIG_UI_TUNER_CX + (lv_coord_t)((OPENRIG_UI_TUNER_NEEDLE_OUT * sine) / 32767);
    tuner_needle_points[1].y = OPENRIG_UI_TUNER_CY - (lv_coord_t)((OPENRIG_UI_TUNER_NEEDLE_OUT * cosine) / 32767);
    lv_line_set_points(tuner_needle, tuner_needle_points, 2);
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
        lv_label_set_text(tuner_cents_label, "Play a string");
        lv_obj_set_style_text_color(tuner_cents_label, lv_color_hex(OPENRIG_UI_COLOR_MUTED), LV_PART_MAIN);
        lv_obj_set_style_text_color(tuner_flat_arrow, lv_color_hex(OPENRIG_UI_COLOR_LINE), LV_PART_MAIN);
        lv_obj_set_style_text_color(tuner_sharp_arrow, lv_color_hex(OPENRIG_UI_COLOR_LINE), LV_PART_MAIN);
        lv_obj_add_flag(tuner_needle, LV_OBJ_FLAG_HIDDEN);
        // Values outside the scale light no ticks.
        lv_meter_set_indicator_start_value(tuner_meter, tuner_lit_ticks, OPENRIG_UI_CENTS_RANGE + 1);
        lv_meter_set_indicator_end_value(tuner_meter, tuner_lit_ticks, OPENRIG_UI_CENTS_RANGE + 1);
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
    openrig_ui_place_needle(tuner_shown_x16);
    lv_meter_set_indicator_start_value(tuner_meter, tuner_lit_ticks, shown_cents < 0 ? shown_cents : 0);
    lv_meter_set_indicator_end_value(tuner_meter, tuner_lit_ticks, shown_cents > 0 ? shown_cents : 0);

    snprintf(text, sizeof(text), "%+d cents", status->tuner_cents);
    openrig_ui_set_text_if_changed(tuner_cents_label, text);

    color = openrig_ui_tuner_color(status->tuner_cents);
    if (color != tuner_shown_color)
    {
        lv_color_t value = lv_color_hex(color);
        uint8_t in_tune = color == OPENRIG_UI_COLOR_IN_TUNE;

        tuner_shown_color = color;
        tuner_lit_ticks->type_data.scale_lines.color_start = value;
        tuner_lit_ticks->type_data.scale_lines.color_end = value;
        lv_obj_invalidate(tuner_meter);
        lv_obj_set_style_line_color(tuner_needle, value, LV_PART_MAIN);
        lv_obj_set_style_text_color(tuner_note_label, in_tune ? value : lv_color_hex(OPENRIG_UI_COLOR_TEXT),
                                    LV_PART_MAIN);
        lv_obj_set_style_text_color(tuner_sharp_label, in_tune ? value : lv_color_hex(OPENRIG_UI_COLOR_TEXT),
                                    LV_PART_MAIN);
        lv_obj_set_style_text_color(tuner_cents_label, value, LV_PART_MAIN);
        lv_obj_set_style_text_color(tuner_flat_arrow,
                                    (in_tune || (status->tuner_cents < 0)) ? value :
                                    lv_color_hex(OPENRIG_UI_COLOR_LINE), LV_PART_MAIN);
        lv_obj_set_style_text_color(tuner_sharp_arrow,
                                    (in_tune || (status->tuner_cents > 0)) ? value :
                                    lv_color_hex(OPENRIG_UI_COLOR_LINE), LV_PART_MAIN);
    }
    else if (color != OPENRIG_UI_COLOR_IN_TUNE)
    {
        lv_color_t value = lv_color_hex(color);
        lv_obj_set_style_text_color(tuner_flat_arrow, (status->tuner_cents < 0) ? value :
                                    lv_color_hex(OPENRIG_UI_COLOR_LINE), LV_PART_MAIN);
        lv_obj_set_style_text_color(tuner_sharp_arrow, (status->tuner_cents > 0) ? value :
                                    lv_color_hex(OPENRIG_UI_COLOR_LINE), LV_PART_MAIN);
    }
}

// Leaves the knob alone while it is being turned
static void openrig_ui_refresh_knob(lv_obj_t* knob, lv_obj_t* label, uint8_t known, uint8_t value)
{
    char text[12];

    if (!known)
    {
        lv_obj_add_state(knob, LV_STATE_DISABLED);
        openrig_ui_set_text_if_changed(label, "--");
        return;
    }
    if (lv_obj_has_state(knob, LV_STATE_DISABLED))
        lv_obj_clear_state(knob, LV_STATE_DISABLED);
    if (lv_obj_has_state(knob, LV_STATE_PRESSED))
        return;
    if (lv_arc_get_value(knob) != value)
    {
        ui_updating = 1;
        lv_arc_set_value(knob, value);
        ui_updating = 0;
    }
    snprintf(text, sizeof(text), "%u%%", openrig_ui_percent(value));
    openrig_ui_set_text_if_changed(label, text);
}

// The amps that are on: "Vox AC30 Top Boost + NAM capture"
static void openrig_ui_refresh_amp(const OpenRigStatus* status)
{
    static char shown_name[100];
    char text[100] = "";
    size_t used = 0;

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
        lv_point_t size;

        strcpy(shown_name, text);
        lv_txt_get_size(&size, text, &lv_font_montserrat_30, 0, 0, 300, LV_TEXT_FLAG_NONE);
        lv_obj_set_style_text_font(amp_name_label, (size.y <= 72) ? &lv_font_montserrat_30 : &lv_font_montserrat_20,
                                   LV_PART_MAIN);
        lv_label_set_text(amp_name_label, text);
    }
}

static void openrig_ui_refresh_tone(const OpenRigStatus* status)
{
    uint8_t known = status->parameters_known && status->parameter_valid[OPENRIG_PARAM_BYPASS];
    uint8_t bypassed = known && (status->parameters[OPENRIG_PARAM_BYPASS] >= 64);
    char text[32];

    openrig_ui_set_hidden(bypass_badge, !bypassed);
    if (current_view != OPENRIG_VIEW_TONE)
        return;

    snprintf(text, sizeof(text), "%02u  %s", (unsigned)status->active_slot + 1, status->preset_name);
    openrig_ui_set_text_if_changed(tone_preset_label, text);
    for (uint8_t index = 0; index < OPENRIG_UI_TONE_KNOB_COUNT; index++)
    {
        uint8_t parameter = tone_knob_def[index].parameter;
        openrig_ui_refresh_knob(tone_knob[index], tone_value_label[index],
                                status->parameters_known && status->parameter_valid[parameter],
                                status->parameters[parameter]);
    }

    if (strcmp(lv_label_get_text(tone_bypass_label), known ? (bypassed ? "BYPASSED" : "ACTIVE") : "--") != 0)
    {
        lv_label_set_text(tone_bypass_label, known ? (bypassed ? "BYPASSED" : "ACTIVE") : "--");
        lv_obj_set_style_bg_color(tone_bypass, lv_color_hex(bypassed ? OPENRIG_UI_COLOR_ERR : OPENRIG_UI_COLOR_OFF),
                                  LV_PART_MAIN);
    }
}

static void openrig_ui_refresh_choices(const OpenRigStatus* status)
{
    char text[32];

    if (current_view != OPENRIG_VIEW_GLOBAL)
        return;

    for (uint8_t index = 0; index < OPENRIG_UI_CHOICE_COUNT; index++)
    {
        const OpenRigChoice* choice = &choice_def[index];
        uint8_t value = status->parameters[choice->parameter];

        if (!status->parameters_known || !status->parameter_valid[choice->parameter])
            snprintf(text, sizeof(text), "%s", status->parameters_known ? "N/A" : "--");
        else if (choice->count == 0)
            snprintf(text, sizeof(text), "%u %s", (unsigned)value + 1,
                     (value < OPENRIG_PRESET_COUNT) ? status->preset[value].name : "");
        else if (choice->value[0].name == NULL)
            snprintf(text, sizeof(text), "%u", (unsigned)value + 1);
        else
            snprintf(text, sizeof(text), "%s", choice->value[openrig_ui_choice_index(choice, value)].name);

        if (strcmp(lv_label_get_text(choice_value_label[index]), text) != 0)
        {
            // long preset names are shortened by the label itself, so pick a font first
            lv_coord_t width = lv_txt_get_width(text, strlen(text), &lv_font_montserrat_24, 0, LV_TEXT_FLAG_NONE);
            lv_obj_set_style_text_font(choice_value_label[index],
                                       (width > 244) ? &lv_font_montserrat_16 : &lv_font_montserrat_24, LV_PART_MAIN);
            lv_label_set_text(choice_value_label[index], text);
        }
    }
}

static void openrig_ui_refresh_looper(const OpenRigStatus* status, uint8_t ready)
{
    static const uint32_t state_color[4] =
    {
        OPENRIG_UI_COLOR_MUTED, OPENRIG_UI_COLOR_ERR, OPENRIG_UI_COLOR_IN_TUNE, OPENRIG_UI_COLOR_WARN
    };
    uint8_t usable = ready && status->has_looper && status->looper.known;
    char text[32];

    if (current_view != OPENRIG_VIEW_LOOPER)
        return;

    openrig_ui_set_text_if_changed(looper_message_label, usable ? "" :
                                   (!ready ? "Waiting for ToneX One (USB)" :
                                    (status->has_looper ? "Loading looper..." : "This firmware has no looper")));
    openrig_ui_set_hidden(looper_stop_all, !usable);
    openrig_ui_set_hidden(looper_memory_label, !usable);
    snprintf(text, sizeof(text), "Memory used: %u%%", status->looper.memory_used);
    openrig_ui_set_text_if_changed(looper_memory_label, text);

    for (uint8_t loop = 0; loop < OPENRIG_LOOP_COUNT; loop++)
    {
        uint8_t state = status->looper.state[loop] & 3U;
        lv_color_t color = lv_color_hex(state_color[state]);

        openrig_ui_set_hidden(looper_card[loop], !usable);
        if (!usable)
            continue;

        snprintf(text, sizeof(text), "%u.%u s", status->looper.tenths[loop] / 10, status->looper.tenths[loop] % 10);
        openrig_ui_set_text_if_changed(looper_time_label[loop], (state == OPENRIG_LOOP_EMPTY) ? "" : text);
        openrig_ui_refresh_knob(looper_knob[loop], looper_level_label[loop], 1, status->looper.level[loop]);

        if (strcmp(lv_label_get_text(looper_state_label[loop]), loop_state_name[state]) != 0)
        {
            lv_label_set_text(looper_state_label[loop], loop_state_name[state]);
            lv_obj_set_style_text_color(looper_state_label[loop], color, LV_PART_MAIN);
            lv_label_set_text(looper_tap_label[loop], loop_tap_name[state]);
            lv_obj_set_style_border_color(looper_tap[loop], color, LV_PART_MAIN);
            lv_obj_set_style_border_width(looper_tap[loop], 2, LV_PART_MAIN);
        }
        lv_obj_set_style_border_color(looper_card[loop],
                                      lv_color_hex((loop == status->looper.selected) ? OPENRIG_UI_COLOR_ACCENT :
                                                   OPENRIG_UI_COLOR_PANEL), LV_PART_MAIN);
    }
}

void openrig_ui_refresh(void)
{
    static OpenRigStatus status;        // too large for the task stack next to LVGL
    uint32_t now = openrig_ui_now_ms();

    if (!initialized || ((now - last_refresh_ms) < OPENRIG_UI_REFRESH_MS))
        return;
    last_refresh_ms = now;

    if (!openrig_usb_get_status(&status))
        return;

    if (!status.connected || (status.hello_status != OPENRIG_HELLO_OK))
    {
        blocks_request_sent = 0;
        parameters_request_sent = 0;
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
    if (!status.connected || (status.hello_status != OPENRIG_HELLO_OK))
        looper_view_sent = 0xFF;

    openrig_ui_refresh_tuner(&status);
    openrig_ui_refresh_stage(&status);
    openrig_ui_refresh_presets(&status);
    openrig_ui_refresh_skins(&status, status.connected && (status.hello_status == OPENRIG_HELLO_OK));
    openrig_ui_refresh_blocks(&status);
    openrig_ui_refresh_global(&status);
    openrig_ui_refresh_amp(&status);
    openrig_ui_refresh_tone(&status);
    openrig_ui_refresh_choices(&status);
    openrig_ui_refresh_looper(&status, status.connected && (status.hello_status == OPENRIG_HELLO_OK));
    openrig_ui_refresh_block_editor(&status);
    openrig_ui_refresh_swap();
    openrig_settings_save();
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
