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

#if CONFIG_TONEX_CONTROLLER_OPENRIG_CONTROLLER

#include "openrig_ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_timer.h"
#include "lvgl.h"

#include "openrig_catalog.h"
#include "openrig_icons.h"
#include "openrig_usb.h"

#define OPENRIG_UI_REFRESH_MS       40
#define OPENRIG_UI_COLOR_BG         0x0E1116
#define OPENRIG_UI_COLOR_PANEL      0x1A1F27
#define OPENRIG_UI_COLOR_ACCENT     0xF2C14E
#define OPENRIG_UI_COLOR_MUTED      0x8A96A3
#define OPENRIG_UI_COLOR_IN_TUNE    0x3DDC84
#define OPENRIG_UI_COLOR_ON         0x24352C
#define OPENRIG_UI_COLOR_OFF        0x20252C
#define OPENRIG_UI_COLOR_EMPTY      0x15191F
#define OPENRIG_UI_COLOR_ICON_OFF   0x4A5360
#define OPENRIG_UI_COLOR_LINE       0x2C333D
#define OPENRIG_UI_COLOR_NAV_ACTIVE 0x262C35
#define OPENRIG_UI_STAGE_NAME_WIDTH 520
#define OPENRIG_UI_BLOCK_NAME_WIDTH 96
#define OPENRIG_UI_CHAIN_CHIP_WIDTH 48
#define OPENRIG_UI_CHAIN_CHIP_STEP  53
#define OPENRIG_UI_CHAIN_WIDE_MAX   10
#define OPENRIG_UI_CHAIN_WIDE_WIDTH 64
#define OPENRIG_UI_CHAIN_WIDE_STEP  72
#define OPENRIG_UI_METER_X          100
#define OPENRIG_UI_METER_WIDTH      600
#define OPENRIG_UI_METER_Y          300
#define OPENRIG_UI_NEEDLE_WIDTH     10
#define OPENRIG_UI_CENTS_RANGE      50
#define OPENRIG_UI_IN_TUNE_CENTS    3
#define OPENRIG_UI_VIEW_COUNT       4
#define OPENRIG_UI_PRESET_NAME_WIDTH 116
#define OPENRIG_UI_GLOBAL_SLIDER_COUNT 4
#define OPENRIG_UI_GLOBAL_TOGGLE_COUNT 6
#define OPENRIG_PARAM_VOLUME        18
#define OPENRIG_PARAM_BYPASS        19
#define OPENRIG_PARAM_VOL_FOLLOWS_KNOB 23
#define OPENRIG_PARAM_HP_BOOST      24
#define OPENRIG_PARAM_INPUT_TRIM    25
#define OPENRIG_PARAM_TRAILS        29
#define OPENRIG_PARAM_TUNER_MUTE    32
#define OPENRIG_PARAM_KILL_DRY      36
#define OPENRIG_PARAM_LIMITER       42
#define OPENRIG_PARAM_LIMITER_CEIL  43

enum OpenRigView
{
    OPENRIG_VIEW_STAGE,
    OPENRIG_VIEW_PRESETS,
    OPENRIG_VIEW_BLOCKS,
    OPENRIG_VIEW_GLOBAL
};

enum OpenRigSliderKind
{
    OPENRIG_SLIDER_BLOCK,
    OPENRIG_SLIDER_GLOBAL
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
    LV_SYMBOL_HOME "  STAGE", LV_SYMBOL_LIST "  PRESETS", LV_SYMBOL_AUDIO "  BLOCKS",
    LV_SYMBOL_SETTINGS "  GLOBAL"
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
    { OPENRIG_PARAM_VOLUME, OPENRIG_FORMAT_PERCENT, "Volume" },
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

static lv_obj_t* stage_panel;
static lv_obj_t* preset_panel;
static lv_obj_t* blocks_panel;
static lv_obj_t* global_panel;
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
static lv_obj_t* chain_caption_label;
static lv_obj_t* chain_chip[OPENRIG_BLOCK_COUNT];
static lv_obj_t* chain_icon[OPENRIG_BLOCK_COUNT];
static lv_obj_t* chain_label[OPENRIG_BLOCK_COUNT];
static lv_obj_t* block_editor_icon;
static lv_obj_t* block_loading_label;
static lv_obj_t* block_hint_label;
static lv_obj_t* global_slider[OPENRIG_UI_GLOBAL_SLIDER_COUNT];
static lv_obj_t* global_value_label[OPENRIG_UI_GLOBAL_SLIDER_COUNT];
static lv_obj_t* global_toggle[OPENRIG_UI_GLOBAL_TOGGLE_COUNT];
static lv_obj_t* global_toggle_state[OPENRIG_UI_GLOBAL_TOGGLE_COUNT];
static lv_obj_t* block_editor_panel;
static lv_obj_t* block_editor_title;
static lv_obj_t* block_editor_parameter_label[OPENRIG_BLOCK_PARAMETER_COUNT];
static lv_obj_t* block_editor_slider[OPENRIG_BLOCK_PARAMETER_COUNT];
static lv_obj_t* tuner_panel;
static lv_obj_t* tuner_note_label;
static lv_obj_t* tuner_cents_label;
static lv_obj_t* tuner_needle;
static uint32_t last_refresh_ms;
static uint8_t initialized;
static uint8_t current_view;
static uint8_t editor_block;
static uint8_t ui_updating;
static uint8_t blocks_request_sent;
static uint8_t parameters_request_sent;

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
                                  lv_color_hex(active ? OPENRIG_UI_COLOR_IN_TUNE : OPENRIG_UI_COLOR_PANEL),
                                  LV_PART_MAIN);
}

static void openrig_ui_refresh_tuner(const OpenRigStatus* status);
static void openrig_ui_show_view(enum OpenRigView view);
static void openrig_ui_tuner_tapped(lv_event_t* event);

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

static void openrig_ui_show_view(enum OpenRigView view)
{
    lv_obj_t* panels[OPENRIG_UI_VIEW_COUNT] =
    {
        stage_panel, preset_panel, blocks_panel, global_panel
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
    else if (view == OPENRIG_VIEW_GLOBAL)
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

static void openrig_ui_format_global(char* text, size_t size, uint8_t index, uint8_t value)
{
    int tenths;

    switch (global_slider_def[index].format)
    {
        case OPENRIG_FORMAT_INPUT_TRIM:
            // OpenRig maps 0..64..127 to -15..0..+15 dB.
            tenths = (value <= 64) ? (((int)value - 64) * 150) / 64 : (((int)value - 64) * 150) / 63;
            snprintf(text, size, "%c%d.%d dB", tenths < 0 ? '-' : '+', abs(tenths) / 10, abs(tenths) % 10);
            break;

        case OPENRIG_FORMAT_LIMITER_CEILING:
            // 0..127 maps to -12.7..0.0 dBFS in 0.1 dB steps.
            tenths = 127 - (int)value;
            snprintf(text, size, "%s%d.%d dBFS", tenths ? "-" : "", tenths / 10, tenths % 10);
            break;

        default:
            snprintf(text, size, "%u%%", openrig_ui_percent(value));
            break;
    }
}

static void openrig_ui_slider_event(lv_event_t* event)
{
    OpenRigSliderContext* context = lv_event_get_user_data(event);
    lv_obj_t* slider = lv_event_get_target(event);
    uint8_t value;
    char text[40];

    if (ui_updating)
        return;

    value = (uint8_t)lv_slider_get_value(slider);
    if (context->kind == OPENRIG_SLIDER_GLOBAL)
    {
        uint8_t index = context->id;
        openrig_usb_set_parameter(global_slider_def[index].parameter, value);
        openrig_ui_format_global(text, sizeof(text), index, value);
        lv_label_set_text(global_value_label[index], text);
    }
    else
    {
        uint8_t index = context->id;
        openrig_usb_set_block_parameter(editor_block, index, value);
        snprintf(text, sizeof(text), "%s  %u%%",
                 editor_parameter_name[index], openrig_ui_percent(value));
        lv_label_set_text(block_editor_parameter_label[index], text);
    }
}

static void openrig_ui_toggle_event(lv_event_t* event)
{
    uint8_t* index = lv_event_get_user_data(event);
    uint8_t parameter = global_toggle_def[*index].parameter;
    OpenRigStatus status;

    if (!openrig_usb_get_status(&status) || !status.parameters_known ||
        !status.parameter_valid[parameter])
        return;

    openrig_usb_set_parameter(parameter, status.parameters[parameter] >= 64 ? 0 : 127);
}

static void openrig_ui_editor_back_event(lv_event_t* event)
{
    (void)event;
    lv_obj_add_flag(block_editor_panel, LV_OBJ_FLAG_HIDDEN);
}

static void openrig_ui_create_tuner(lv_obj_t* screen)
{
    lv_obj_t* label;

    tuner_panel = openrig_ui_box(screen, 0, 0, 800, 480, OPENRIG_UI_COLOR_BG, 0);
    lv_obj_add_flag(tuner_panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(tuner_panel, openrig_ui_tuner_tapped, LV_EVENT_CLICKED, NULL);

    label = openrig_ui_label(tuner_panel, &lv_font_montserrat_24, OPENRIG_UI_COLOR_MUTED, 0, 40, 800,
                             LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(label, "TUNER");

    tuner_note_label = openrig_ui_label(tuner_panel, &lv_font_montserrat_48, 0xFFFFFF, 0, 140, 800,
                                        LV_TEXT_ALIGN_CENTER);
    tuner_cents_label = openrig_ui_label(tuner_panel, &lv_font_montserrat_30, OPENRIG_UI_COLOR_MUTED,
                                         0, 220, 800, LV_TEXT_ALIGN_CENTER);

    openrig_ui_box(tuner_panel, OPENRIG_UI_METER_X, OPENRIG_UI_METER_Y + 20, OPENRIG_UI_METER_WIDTH, 8,
                   OPENRIG_UI_COLOR_PANEL, 4);
    openrig_ui_box(tuner_panel, OPENRIG_UI_METER_X + (OPENRIG_UI_METER_WIDTH / 2) - 2, OPENRIG_UI_METER_Y,
                   4, 48, OPENRIG_UI_COLOR_MUTED, 2);
    tuner_needle = openrig_ui_box(tuner_panel, 0, OPENRIG_UI_METER_Y - 6, OPENRIG_UI_NEEDLE_WIDTH, 60,
                                  OPENRIG_UI_COLOR_ACCENT, 4);

    label = openrig_ui_label(tuner_panel, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 0, 420, 800,
                             LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(label, "Press either footswitch or tap the screen to exit");

    lv_obj_add_flag(tuner_panel, LV_OBJ_FLAG_HIDDEN);
}

static void openrig_ui_tuner_tapped(lv_event_t* event)
{
    (void)event;
    openrig_usb_set_tuner(0);
}

static void openrig_ui_create_stage(lv_obj_t* screen)
{
    lv_obj_t* badge;
    lv_obj_t* label;
    lv_coord_t name_height = 2 * lv_font_get_line_height(&lv_font_montserrat_48);
    lv_coord_t chain_x = (800 - ((OPENRIG_BLOCK_COUNT - 1) * OPENRIG_UI_CHAIN_CHIP_STEP) -
                          OPENRIG_UI_CHAIN_CHIP_WIDTH) / 2;

    stage_panel = openrig_ui_box(screen, 0, 0, 800, 420, OPENRIG_UI_COLOR_BG, 0);
    badge = openrig_ui_box(stage_panel, 34, 30, 170, 170, OPENRIG_UI_COLOR_PANEL, 24);
    lv_obj_set_style_border_width(badge, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(badge, lv_color_hex(OPENRIG_UI_COLOR_ACCENT), LV_PART_MAIN);
    label = openrig_ui_label(badge, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 0, 26, 170,
                             LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(label, "PRESET");
    preset_number_label = openrig_ui_label(badge, &lv_font_montserrat_48, OPENRIG_UI_COLOR_ACCENT, 0, 68,
                                           170, LV_TEXT_ALIGN_CENTER);
    preset_name_label = openrig_ui_wrapped_label(stage_panel, &lv_font_montserrat_48, 0xFFFFFF, 236,
                                                 30 + ((170 - name_height) / 2),
                                                 OPENRIG_UI_STAGE_NAME_WIDTH, LV_TEXT_ALIGN_LEFT);

    // Read-only signal chain: tap targets stay off Stage so nothing changes by accident.
    chain_caption_label = openrig_ui_label(stage_panel, &lv_font_montserrat_14, OPENRIG_UI_COLOR_MUTED, 0, 222,
                                           800, LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(chain_caption_label, "ACTIVE SIGNAL CHAIN");
    lv_obj_add_flag(chain_caption_label, LV_OBJ_FLAG_HIDDEN);
    chain_panel = openrig_ui_box(stage_panel, 0, 244, 800, 92, OPENRIG_UI_COLOR_BG, 0);
    chain_line = openrig_ui_box(chain_panel, chain_x, 45, (OPENRIG_BLOCK_COUNT - 1) * OPENRIG_UI_CHAIN_CHIP_STEP +
                                OPENRIG_UI_CHAIN_CHIP_WIDTH, 2, OPENRIG_UI_COLOR_LINE, 1);
    for (uint8_t index = 0; index < OPENRIG_BLOCK_COUNT; index++)
    {
        chain_chip[index] = openrig_ui_box(chain_panel, chain_x + (index * OPENRIG_UI_CHAIN_CHIP_STEP), 4,
                                           OPENRIG_UI_CHAIN_CHIP_WIDTH, 84, OPENRIG_UI_COLOR_OFF, 10);
        chain_icon[index] = openrig_ui_icon(chain_chip[index], openrig_icon_small[OPENRIG_ICON_UNKNOWN],
                                            (OPENRIG_UI_CHAIN_CHIP_WIDTH - 32) / 2, 10);
        chain_label[index] = openrig_ui_label(chain_chip[index], &lv_font_montserrat_14,
                                              OPENRIG_UI_COLOR_MUTED, 0, 54, OPENRIG_UI_CHAIN_CHIP_WIDTH,
                                              LV_TEXT_ALIGN_CENTER);
    }
    lv_obj_add_flag(chain_panel, LV_OBJ_FLAG_HIDDEN);
    chain_message_label = openrig_ui_label(stage_panel, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 0,
                                           278, 800, LV_TEXT_ALIGN_CENTER);

    status_label = openrig_ui_label(stage_panel, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 34, 372,
                                    360, LV_TEXT_ALIGN_LEFT);
    label = openrig_ui_label(stage_panel, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 396, 372, 370,
                             LV_TEXT_ALIGN_RIGHT);
    lv_label_set_text(label, "FS1 prev | FS2 next | hold FS2 tuner");
}

static void openrig_ui_create_presets(lv_obj_t* screen)
{
    lv_obj_t* label;
    preset_panel = openrig_ui_box(screen, 0, 0, 800, 420, OPENRIG_UI_COLOR_BG, 0);
    for (uint8_t slot = 0; slot < OPENRIG_PRESET_COUNT; slot++)
    {
        uint8_t row = slot / 4;
        uint8_t column = slot % 4;
        lv_coord_t x = 20 + (column * 190);
        lv_coord_t y = 18 + (row * 96);
        char number[8];

        preset_card[slot] = openrig_ui_box(preset_panel, x, y, 180, 84,
                                            OPENRIG_UI_COLOR_EMPTY, 12);
        lv_obj_add_flag(preset_card[slot], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(preset_card[slot], openrig_ui_preset_event, LV_EVENT_CLICKED,
                            &preset_slot_context[slot]);
        snprintf(number, sizeof(number), "%02u", (unsigned)slot + 1);
        label = openrig_ui_label(preset_card[slot], &lv_font_montserrat_20,
                                 OPENRIG_UI_COLOR_MUTED, 0, 0, 38, LV_TEXT_ALIGN_LEFT);
        lv_label_set_text(label, number);
        lv_obj_align(label, LV_ALIGN_LEFT_MID, 12, 0);
        preset_grid_name_label[slot] = openrig_ui_wrapped_label(preset_card[slot], &lv_font_montserrat_20,
                                                                 0xFFFFFF, 0, 0,
                                                                 OPENRIG_UI_PRESET_NAME_WIDTH,
                                                                 LV_TEXT_ALIGN_LEFT);
        lv_obj_align(preset_grid_name_label[slot], LV_ALIGN_LEFT_MID, 52, 0);
        lv_label_set_text(preset_grid_name_label[slot], "");
        preset_slot_context[slot] = slot;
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
        lv_coord_t x = 18 + (column * 110);
        lv_coord_t y = 30 + (row * 180);

        block_card[block] = openrig_ui_box(blocks_panel, x, y, 104, 158,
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
                                            (104 - 48) / 2, 12);
        block_model_label[block] = openrig_ui_wrapped_label(block_card[block], &lv_font_montserrat_20,
                                                            0xFFFFFF, 4, 66, OPENRIG_UI_BLOCK_NAME_WIDTH,
                                                            LV_TEXT_ALIGN_CENTER);
        block_category_label[block] = openrig_ui_label(block_card[block], &lv_font_montserrat_14,
                                                        OPENRIG_UI_COLOR_MUTED, 4, 124, 96,
                                                        LV_TEXT_ALIGN_CENTER);
    }
    block_hint_label = openrig_ui_label(blocks_panel, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED,
                                        0, 378, 800, LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(block_hint_label, "Tap a block to toggle  |  Hold a block for settings");
    lv_obj_add_flag(block_hint_label, LV_OBJ_FLAG_HIDDEN);
}

static void openrig_ui_create_global(lv_obj_t* screen)
{
    global_panel = openrig_ui_box(screen, 0, 0, 800, 420, OPENRIG_UI_COLOR_BG, 0);
    for (uint8_t index = 0; index < OPENRIG_UI_GLOBAL_SLIDER_COUNT; index++)
    {
        lv_obj_t* card = openrig_ui_box(global_panel, 20 + (index * 192), 20, 176, 170,
                                        OPENRIG_UI_COLOR_PANEL, 12);
        lv_obj_t* name = openrig_ui_label(card, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED,
                                          8, 14, 160, LV_TEXT_ALIGN_CENTER);

        lv_label_set_text(name, global_slider_def[index].name);
        global_value_label[index] = openrig_ui_label(card, &lv_font_montserrat_30, 0xFFFFFF,
                                                     8, 52, 160, LV_TEXT_ALIGN_CENTER);
        lv_label_set_text(global_value_label[index], "--");
        global_slider[index] = lv_slider_create(card);
        lv_obj_set_pos(global_slider[index], 18, 122);
        lv_obj_set_size(global_slider[index], 140, 20);
        lv_slider_set_range(global_slider[index], 0, 127);
        lv_obj_set_style_bg_color(global_slider[index], lv_color_hex(OPENRIG_UI_COLOR_OFF),
                                  LV_PART_MAIN);
        lv_obj_set_style_bg_color(global_slider[index], lv_color_hex(OPENRIG_UI_COLOR_ACCENT),
                                  LV_PART_INDICATOR);
        lv_obj_set_style_bg_color(global_slider[index], lv_color_hex(0xFFFFFF), LV_PART_KNOB);
        global_slider_context[index].id = index;
        global_slider_context[index].kind = OPENRIG_SLIDER_GLOBAL;
        lv_obj_add_event_cb(global_slider[index], openrig_ui_slider_event, LV_EVENT_VALUE_CHANGED,
                            &global_slider_context[index]);
    }

    for (uint8_t index = 0; index < OPENRIG_UI_GLOBAL_TOGGLE_COUNT; index++)
    {
        lv_obj_t* name;

        global_toggle[index] = openrig_ui_box(global_panel, 20 + (index * 128), 208, 120, 170,
                                              OPENRIG_UI_COLOR_OFF, 12);
        lv_obj_add_flag(global_toggle[index], LV_OBJ_FLAG_CLICKABLE);
        global_toggle_context[index] = index;
        lv_obj_add_event_cb(global_toggle[index], openrig_ui_toggle_event, LV_EVENT_CLICKED,
                            &global_toggle_context[index]);
        name = openrig_ui_label(global_toggle[index], &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED,
                                4, 20, 112, LV_TEXT_ALIGN_CENTER);
        lv_label_set_long_mode(name, LV_LABEL_LONG_WRAP);
        lv_label_set_text(name, global_toggle_def[index].name);
        global_toggle_state[index] = openrig_ui_label(global_toggle[index], &lv_font_montserrat_20,
                                                      0xFFFFFF, 2, 110, 116, LV_TEXT_ALIGN_CENTER);
        lv_label_set_text(global_toggle_state[index], "--");
    }
}

static void openrig_ui_create_block_editor(lv_obj_t* screen)
{
    lv_obj_t* back;
    lv_obj_t* back_label;

    block_editor_panel = openrig_ui_box(screen, 24, 24, 752, 370, OPENRIG_UI_COLOR_BG, 16);
    lv_obj_set_style_border_width(block_editor_panel, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(block_editor_panel, lv_color_hex(OPENRIG_UI_COLOR_ACCENT), LV_PART_MAIN);
    block_editor_icon = openrig_ui_icon(block_editor_panel, openrig_icon_large[OPENRIG_ICON_UNKNOWN], 18, 10);
    block_editor_title = openrig_ui_label(block_editor_panel, &lv_font_montserrat_24, 0xFFFFFF,
                                          80, 22, 520, LV_TEXT_ALIGN_LEFT);
    back = openrig_ui_box(block_editor_panel, 620, 12, 108, 48, OPENRIG_UI_COLOR_PANEL, 8);
    lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(back, openrig_ui_editor_back_event, LV_EVENT_CLICKED, NULL);
    back_label = openrig_ui_label(back, &lv_font_montserrat_20, OPENRIG_UI_COLOR_ACCENT,
                                  0, 12, 108, LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(back_label, "BACK");

    for (uint8_t index = 0; index < OPENRIG_BLOCK_PARAMETER_COUNT; index++)
    {
        uint8_t row = index / 2;
        uint8_t column = index % 2;
        lv_coord_t x = 32 + (column * 360);
        lv_coord_t y = 82 + (row * 132);
        lv_obj_t* card = openrig_ui_box(block_editor_panel, x, y, 336, 116,
                                         OPENRIG_UI_COLOR_PANEL, 10);

        block_editor_parameter_label[index] =
            openrig_ui_label(card, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED,
                             12, 12, 312, LV_TEXT_ALIGN_CENTER);
        block_editor_slider[index] = lv_slider_create(card);
        lv_obj_set_pos(block_editor_slider[index], 24, 68);
        lv_obj_set_size(block_editor_slider[index], 288, 18);
        lv_slider_set_range(block_editor_slider[index], 0, 127);
        lv_obj_set_style_bg_color(block_editor_slider[index], lv_color_hex(OPENRIG_UI_COLOR_OFF),
                                  LV_PART_MAIN);
        lv_obj_set_style_bg_color(block_editor_slider[index], lv_color_hex(OPENRIG_UI_COLOR_ACCENT),
                                  LV_PART_INDICATOR);
        lv_obj_set_style_bg_color(block_editor_slider[index], lv_color_hex(0xFFFFFF), LV_PART_KNOB);
        editor_slider_context[index].id = index;
        editor_slider_context[index].kind = OPENRIG_SLIDER_BLOCK;
        lv_obj_add_event_cb(block_editor_slider[index], openrig_ui_slider_event,
                            LV_EVENT_VALUE_CHANGED, &editor_slider_context[index]);
    }
    lv_obj_add_flag(block_editor_panel, LV_OBJ_FLAG_HIDDEN);
}

static void openrig_ui_create_navigation(lv_obj_t* screen)
{
    for (uint8_t index = 0; index < OPENRIG_UI_VIEW_COUNT; index++)
    {
        lv_coord_t x = 22 + (index * 190);
        nav_button[index] = openrig_ui_box(screen, x, 426, 180, 50, OPENRIG_UI_COLOR_PANEL, 10);
        lv_obj_set_style_border_side(nav_button[index], LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
        lv_obj_set_style_border_color(nav_button[index], lv_color_hex(OPENRIG_UI_COLOR_ACCENT), LV_PART_MAIN);
        lv_obj_add_flag(nav_button[index], LV_OBJ_FLAG_CLICKABLE);
        view_context[index] = (enum OpenRigView)index;
        lv_obj_add_event_cb(nav_button[index], openrig_ui_nav_event, LV_EVENT_CLICKED,
                            &view_context[index]);
        nav_label[index] = openrig_ui_label(nav_button[index], &lv_font_montserrat_20,
                                             OPENRIG_UI_COLOR_MUTED, 0, 13, 180,
                                             LV_TEXT_ALIGN_CENTER);
        lv_label_set_text(nav_label[index], view_name[index]);
    }
}

void openrig_ui_init(void)
{
    lv_obj_t* screen = lv_obj_create(NULL);

    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, lv_color_hex(OPENRIG_UI_COLOR_BG), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);

    openrig_ui_create_stage(screen);
    openrig_ui_create_presets(screen);
    openrig_ui_create_blocks(screen);
    openrig_ui_create_global(screen);
    openrig_ui_create_block_editor(screen);
    openrig_ui_create_navigation(screen);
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
        snprintf(text, size, "Waiting for ToneX One (USB)");
    else if (status->hello_status == OPENRIG_HELLO_OK)
        snprintf(text, size, "OpenRig %u.%u.%u connected", status->firmware_major,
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
    lv_coord_t width;
    lv_coord_t step;
    lv_coord_t x;

    if (!(ready && status->blocks_known))
    {
        chain_shown_count = 0xFF;
        if (!lv_obj_has_flag(chain_panel, LV_OBJ_FLAG_HIDDEN))
            lv_obj_add_flag(chain_panel, LV_OBJ_FLAG_HIDDEN);
        if (ready)
            lv_obj_clear_flag(chain_caption_label, LV_OBJ_FLAG_HIDDEN);
        else
            lv_obj_add_flag(chain_caption_label, LV_OBJ_FLAG_HIDDEN);
        openrig_ui_set_text_if_changed(chain_message_label, ready ? "Loading signal chain..." : "");
        return;
    }
    lv_obj_clear_flag(chain_caption_label, LV_OBJ_FLAG_HIDDEN);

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
    width = (count <= OPENRIG_UI_CHAIN_WIDE_MAX) ? OPENRIG_UI_CHAIN_WIDE_WIDTH : OPENRIG_UI_CHAIN_CHIP_WIDTH;
    step = (count <= OPENRIG_UI_CHAIN_WIDE_MAX) ? OPENRIG_UI_CHAIN_WIDE_STEP : OPENRIG_UI_CHAIN_CHIP_STEP;
    x = (800 - ((count - 1) * step) - width) / 2;
    lv_obj_set_pos(chain_line, x, 45);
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
        lv_obj_set_pos(chain_chip[index], x + (index * step), 4);
        lv_obj_set_width(chain_chip[index], width);
        lv_obj_set_x(chain_icon[index], (width - 32) / 2);
        lv_obj_set_width(chain_label[index], width);
        lv_img_set_src(chain_icon[index], openrig_icon_small[style->icon]);
        openrig_ui_style_block(chain_chip[index], chain_icon[index], style, 1);
        lv_label_set_text(chain_label[index], style->short_name);
        lv_obj_set_style_text_color(chain_label[index], lv_color_hex(0xFFFFFF), LV_PART_MAIN);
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
        openrig_ui_set_wrapped_text(preset_name_label, &lv_font_montserrat_48,
                                    OPENRIG_UI_STAGE_NAME_WIDTH, name);
    }

    openrig_ui_refresh_chain(status, ready);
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
            if (!filled)
                openrig_ui_set_wrapped_text(preset_grid_name_label[slot], &lv_font_montserrat_20,
                                            OPENRIG_UI_PRESET_NAME_WIDTH, "--");
            else if (status->preset[slot].name[0] != 0)
                openrig_ui_set_wrapped_text(preset_grid_name_label[slot], &lv_font_montserrat_20,
                                            OPENRIG_UI_PRESET_NAME_WIDTH, status->preset[slot].name);
            else
                openrig_ui_set_wrapped_text(preset_grid_name_label[slot], &lv_font_montserrat_20,
                                            OPENRIG_UI_PRESET_NAME_WIDTH, "(unnamed)");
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
            openrig_ui_set_wrapped_text(block_model_label[index], &lv_font_montserrat_20,
                                        OPENRIG_UI_BLOCK_NAME_WIDTH, text);
            lv_label_set_text(block_category_label[index], openrig_catalog_category_name(block->category));
        }
        if (changed || (active != was_active))
        {
            openrig_ui_style_block(block_card[index], block_icon[index], style, active);
            lv_obj_set_style_text_color(block_model_label[index],
                                        lv_color_hex(active ? 0xFFFFFF : OPENRIG_UI_COLOR_MUTED),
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

        if (status->parameters_known && status->parameter_valid[parameter])
        {
            lv_obj_clear_state(global_slider[index], LV_STATE_DISABLED);
            if (!lv_obj_has_state(global_slider[index], LV_STATE_PRESSED) &&
                (lv_slider_get_value(global_slider[index]) != value))
            {
                ui_updating = 1;
                lv_slider_set_value(global_slider[index], value, LV_ANIM_OFF);
                ui_updating = 0;
            }
            openrig_ui_format_global(text, sizeof(text), index, value);
        }
        else
        {
            lv_obj_add_state(global_slider[index], LV_STATE_DISABLED);
            // Older OpenRig firmware omits newer settings such as the limiter.
            snprintf(text, sizeof(text), "%s", status->parameters_known ? "N/A" : "--");
        }
        openrig_ui_set_text_if_changed(global_value_label[index], text);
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
                lv_obj_set_style_bg_color(block_editor_slider[index], accent, LV_PART_INDICATOR);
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
        if (model != NULL)
            snprintf(editor_parameter_name[index], sizeof(editor_parameter_name[index]), "%s", name);

        if (!used)
        {
            lv_obj_add_flag(block_editor_slider[index], LV_OBJ_FLAG_HIDDEN);
            lv_label_set_text(block_editor_parameter_label[index], "");
            continue;
        }

        lv_obj_clear_flag(block_editor_slider[index], LV_OBJ_FLAG_HIDDEN);
        if (lv_slider_get_value(block_editor_slider[index]) != block->parameter[index])
        {
            ui_updating = 1;
            lv_slider_set_value(block_editor_slider[index], block->parameter[index], LV_ANIM_OFF);
            ui_updating = 0;
        }
        snprintf(text, sizeof(text), "%.40s  %u%%", name, openrig_ui_percent(block->parameter[index]));
        openrig_ui_set_text_if_changed(block_editor_parameter_label[index], text);
    }
}

static void openrig_ui_refresh_tuner(const OpenRigStatus* status)
{
    char text[32];
    uint8_t has_note = status->tuner_active && (status->tuner_note > 0);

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
        shown_valid = 0;
    }

    if (shown_valid && shown.tuner_on &&
        (has_note == (shown.tuner_active && (shown.tuner_note > 0))) &&
        (status->tuner_note == shown.tuner_note) && (status->tuner_cents == shown.tuner_cents))
        return;

    if (has_note)
    {
        int cents = status->tuner_cents;
        int clamped = cents;
        uint8_t in_tune = abs(cents) <= OPENRIG_UI_IN_TUNE_CENTS;

        if (clamped > OPENRIG_UI_CENTS_RANGE)
            clamped = OPENRIG_UI_CENTS_RANGE;
        if (clamped < -OPENRIG_UI_CENTS_RANGE)
            clamped = -OPENRIG_UI_CENTS_RANGE;

        snprintf(text, sizeof(text), "%s%d", note_name[status->tuner_note % 12],
                 (status->tuner_note / 12) - 1);
        lv_label_set_text(tuner_note_label, text);
        snprintf(text, sizeof(text), "%+d cents", cents);
        lv_label_set_text(tuner_cents_label, text);

        lv_obj_set_x(tuner_needle, OPENRIG_UI_METER_X + (OPENRIG_UI_METER_WIDTH / 2) -
                     (OPENRIG_UI_NEEDLE_WIDTH / 2) +
                     ((clamped * (OPENRIG_UI_METER_WIDTH / 2)) / OPENRIG_UI_CENTS_RANGE));
        lv_obj_set_style_bg_color(tuner_needle,
                                  lv_color_hex(in_tune ? OPENRIG_UI_COLOR_IN_TUNE :
                                               OPENRIG_UI_COLOR_ACCENT), LV_PART_MAIN);
        lv_obj_clear_flag(tuner_needle, LV_OBJ_FLAG_HIDDEN);
    }
    else
    {
        lv_label_set_text(tuner_note_label, "--");
        lv_label_set_text(tuner_cents_label, "Play a string");
        lv_obj_add_flag(tuner_needle, LV_OBJ_FLAG_HIDDEN);
    }
}

void openrig_ui_refresh(void)
{
    OpenRigStatus status;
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
    else if ((current_view == OPENRIG_VIEW_STAGE) && !status.blocks_known && !blocks_request_sent)
    {
        // One read per connection for the Stage signal chain; later preset changes are pushed
        // by the pedal with BLOCKS, so Stage never polls.
        openrig_usb_request_blocks();
        blocks_request_sent = 1;
    }
    else if ((current_view == OPENRIG_VIEW_GLOBAL) && !parameters_request_sent)
    {
        openrig_usb_request_parameters();
        parameters_request_sent = 1;
    }

    openrig_ui_refresh_tuner(&status);
    openrig_ui_refresh_stage(&status);
    openrig_ui_refresh_presets(&status);
    openrig_ui_refresh_blocks(&status);
    openrig_ui_refresh_global(&status);
    openrig_ui_refresh_block_editor(&status);
    shown = status;
    shown_valid = 1;
}

#else

void openrig_ui_init(void)
{
}

void openrig_ui_refresh(void)
{
}

#endif
