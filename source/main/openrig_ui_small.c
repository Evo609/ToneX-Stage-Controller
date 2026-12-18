/*
 OpenRig stage view for small non-touch displays (Waveshare 1.69", 240x280 or 280x240).
 Part of the OpenRig port of TonexOneController by Greg Smith, based on the fork by buzzyc.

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

// The edition for the IK firmware has its own small Stage: tonex_ui_small.c
#if CONFIG_TONEX_CONTROLLER_OPENRIG_CONTROLLER && CONFIG_TONEX_CONTROLLER_DISPLAY_SMALL && !CONFIG_TONEX_CONTROLLER_IK_STAGE

#include "openrig_ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_timer.h"
#include "lvgl.h"

#include "openrig_catalog.h"
#include "openrig_icons.h"
#include "openrig_usb.h"

#define REFRESH_MS              40
#define REQUEST_INTERVAL_MS     1000

#define COLOR_BG                0x000000
#define COLOR_TEXT              0xFFFFFF
#define COLOR_ACCENT            0xF2C14E
#define COLOR_MUTED             0x8A96A3
#define COLOR_AMP               0xFF7A6B
#define COLOR_BYPASS            0xD83A3A
#define COLOR_BT                0x4DA3FF
#define COLOR_IN_TUNE           0x3DDC84
#define COLOR_LINE              0x2C333D

#define CATEGORY_AMP            32
#define CATEGORY_CAB            33
#define BLOCK_FLAG_ON           0x01
#define PARAM_BYPASS            19

#define FX_MAX                  (OPENRIG_BLOCK_COUNT)
#define FX_AREA_H               92
#define NAME_BOX_H              76
#define TUNER_RANGE_CENTS       50
#define TUNER_IN_TUNE_CENTS     3
#define TUNER_NEEDLE_W          10

typedef struct
{
    uint8_t category;
    uint8_t icon;
    uint32_t color;
    const char* name;
} tFxStyle;

// same colours as the large OpenRig UI
static const tFxStyle FxStyles[] =
{
    { 1,  OPENRIG_ICON_GATE,     0x9AA5B1, "Gate" },
    { 2,  OPENRIG_ICON_COMP,     0x2EC4B6, "Comp" },
    { 3,  OPENRIG_ICON_DRIVE,    0xF5A524, "Drive" },
    { 4,  OPENRIG_ICON_EQ,       0x8B9DFF, "EQ" },
    { 5,  OPENRIG_ICON_FILTER,   0x7ED957, "Filter" },
    { 6,  OPENRIG_ICON_MOD1,     0xB46CFF, "Mod" },
    { 7,  OPENRIG_ICON_MOD2,     0xD36CFF, "Mod" },
    { 8,  OPENRIG_ICON_PITCH,    0xFF6FB5, "Pitch" },
    { 9,  OPENRIG_ICON_DELAY,    0x2FA8FF, "Delay" },
    { 10, OPENRIG_ICON_REVERB,   0x5B7CFF, "Reverb" },
    { 11, OPENRIG_ICON_ACOUSTIC, 0xD8B26E, "Acous" },
    { 12, OPENRIG_ICON_FREEZE,   0x9EE7FF, "Freeze" },
    { 13, OPENRIG_ICON_BOOST,    0xFF7A45, "Boost" },
    { 14, OPENRIG_ICON_FEEDBACK, 0xFF5C8A, "Fdbk" },
};

static const tFxStyle FxUnknown = { 0, OPENRIG_ICON_UNKNOWN, COLOR_MUTED, "FX" };

static const char* const NoteNames[12] =
{
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};

static lv_obj_t* stage_panel;
static lv_obj_t* message_panel;
static lv_obj_t* message_label;
static lv_obj_t* message_hint_label;
static lv_obj_t* tuner_panel;
static lv_obj_t* tuner_note_label;
static lv_obj_t* tuner_cents_label;
static lv_obj_t* tuner_needle;
static lv_obj_t* bt_label;
static lv_obj_t* bypass_label;
static lv_obj_t* number_label;
static lv_obj_t* name_label;
static lv_obj_t* amp_label[2];
static lv_obj_t* fx_icon[FX_MAX];
static lv_obj_t* fx_label[FX_MAX];

static lv_coord_t screen_w;
static lv_coord_t screen_h;
static lv_coord_t fx_y;
static lv_coord_t amp_y;
static uint8_t initialized;
static uint8_t bt_connected;
static uint8_t shown_valid;
static uint32_t last_refresh_ms;
static uint32_t last_request_ms;

// Only used from the display task; too large for its stack to hold twice
static OpenRigStatus status;
static OpenRigStatus shown;

static uint32_t now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

static void set_hidden(lv_obj_t* obj, uint8_t hidden)
{
    if (hidden)
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

static lv_obj_t* make_panel(lv_obj_t* parent)
{
    lv_obj_t* panel = lv_obj_create(parent);

    lv_obj_remove_style_all(panel);
    lv_obj_set_pos(panel, 0, 0);
    lv_obj_set_size(panel, screen_w, screen_h);
    lv_obj_set_style_bg_color(panel, lv_color_hex(COLOR_BG), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    return panel;
}

static lv_obj_t* make_label(lv_obj_t* parent, const lv_font_t* font, uint32_t color,
                            lv_coord_t x, lv_coord_t y, lv_coord_t width)
{
    lv_obj_t* label = lv_label_create(parent);

    lv_label_set_text(label, "");
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_width(label, width);
    return label;
}

// Widest single word, to avoid fonts that would break a name inside a word
static lv_coord_t widest_word(const char* text, const lv_font_t* font)
{
    lv_coord_t widest = 0;

    while (*text != 0)
    {
        uint32_t length = strcspn(text, " ");
        lv_coord_t width = lv_txt_get_width(text, length, font, 0, LV_TEXT_FLAG_NONE);

        if (width > widest)
            widest = width;
        text += length;
        while (*text == ' ')
            text++;
    }
    return widest;
}

// Largest font that shows the whole preset name in its box
static void set_name(const char* name)
{
    static const lv_font_t* const fonts[] =
    {
        &lv_font_montserrat_48, &lv_font_montserrat_40, &lv_font_montserrat_34, &lv_font_montserrat_30,
        &lv_font_montserrat_24, &lv_font_montserrat_20, &lv_font_montserrat_16
    };
    const uint8_t count = sizeof(fonts) / sizeof(fonts[0]);
    lv_coord_t width = lv_obj_get_style_width(name_label, LV_PART_MAIN);
    lv_point_t size;
    uint8_t index;

    for (index = 0; index < count; index++)
    {
        lv_txt_get_size(&size, name, fonts[index], 0, 0, width, LV_TEXT_FLAG_NONE);
        // a name without spaces may have to break anyway, so accept that from size 24 down
        if ((size.y <= NAME_BOX_H) && ((index >= 4) || (widest_word(name, fonts[index]) <= width)))
            break;
    }
    if (index == count)
        index = count - 1;

    lv_obj_set_style_text_font(name_label, fonts[index], LV_PART_MAIN);
    lv_label_set_text(name_label, name);
    lv_obj_set_style_translate_y(name_label, (NAME_BOX_H - size.y) / 2, LV_PART_MAIN);
}

// "Vox AC30 Top Boost (British Class-A EL84 Chime)" -> "Vox AC30 Top Boost"
static void amp_name(const OpenRigBlock* block, char* text, size_t size)
{
    const OpenRigCatalogModel* model;
    char* bracket;

    if (block->model == 0)
    {
        snprintf(text, size, "NAM capture");
        return;
    }

    model = openrig_catalog_find_model(block->category, block->model);
    if (model == NULL)
    {
        snprintf(text, size, "Amp model %u", block->model);
        return;
    }

    snprintf(text, size, "%s", model->name);
    bracket = strstr(text, " (");
    if (bracket != NULL)
        *bracket = 0;
}

static void refresh_amp(void)
{
    // the labels shorten their own copy, so keep the full names for measuring
    char text[2][64];
    uint8_t line = 0;

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    // The IK firmware does not say which amp the tone model is: the line tells the cabinet
    for (uint8_t index = 0; (index < OPENRIG_BLOCK_COUNT) && status.blocks_known; index++)
    {
        const OpenRigBlock* block = &status.block[index];

        if (block->category == CATEGORY_CAB)
        {
            snprintf(text[line++], sizeof(text[0]), "%s", !(block->flags & BLOCK_FLAG_ON) ? "Tone model, no cab" :
                     (block->model == 1) ? "Tone model + VIR cab" : "Tone model + its cab");
            break;
        }
    }
    if (line == 0)
        snprintf(text[line++], sizeof(text[0]), "%s", status.blocks_known ? "Tone model" : "");
#else
    for (uint8_t index = 0; (index < OPENRIG_BLOCK_COUNT) && (line < 2) && status.blocks_known; index++)
    {
        const OpenRigBlock* block = &status.block[status.chain_order[index]];

        if ((block->category == CATEGORY_AMP) && (block->flags & BLOCK_FLAG_ON))
        {
            amp_name(block, text[line], sizeof(text[line]));
            line++;
        }
    }

    if ((line == 0) && status.blocks_known)
        snprintf(text[line++], sizeof(text[0]), "Amp off");
#endif

    for (uint8_t index = 0; index < line; index++)
    {
        const lv_font_t* font = &lv_font_montserrat_20;
        uint8_t wide = lv_txt_get_width(text[index], strlen(text[index]), font, 0, LV_TEXT_FLAG_NONE) >
                       (screen_w - 20);
        // one amp gets the space of both lines, two share it
        uint8_t wrap = wide && (line == 1);

        if (wide && !wrap)
            font = &lv_font_montserrat_16;
        lv_obj_set_style_text_font(amp_label[index], font, LV_PART_MAIN);
        lv_obj_set_height(amp_label[index], (wrap ? 2 : 1) * lv_font_get_line_height(font));
        lv_obj_set_y(amp_label[index], amp_y + (((line == 1) && !wrap) ? 11 : (index * 22)));
        lv_label_set_text(amp_label[index], text[index]);
    }

    while (line < 2)
        lv_label_set_text(amp_label[line++], "");
}

static const tFxStyle* fx_style(uint8_t category)
{
    for (uint8_t index = 0; index < (sizeof(FxStyles) / sizeof(FxStyles[0])); index++)
    {
        if (FxStyles[index].category == category)
            return &FxStyles[index];
    }
    return &FxUnknown;
}

static void refresh_fx(void)
{
    const tFxStyle* active[FX_MAX];
    const lv_img_dsc_t* const* icons = openrig_icon_large;
    uint8_t count = 0;
    uint8_t per_row = 5;
    uint8_t first_row;
    uint8_t rows;
    lv_coord_t cell_w;
    lv_coord_t row_h;
    lv_coord_t icon_size;

    for (uint8_t index = 0; (index < OPENRIG_BLOCK_COUNT) && status.blocks_known; index++)
    {
        const OpenRigBlock* block = &status.block[status.chain_order[index]];

        if ((block->flags & BLOCK_FLAG_ON) && (block->category != 0) &&
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
            // the EQ of the IK firmware is always on
            (block->category != 4) &&
#endif
            (block->category != CATEGORY_AMP) && (block->category != CATEGORY_CAB))
            active[count++] = fx_style(block->category);
    }

    // there are 10 effect slots, so two rows always fit
    if (count > (2 * per_row))
        count = 2 * per_row;

    // Up to 5: one row of large icons with captions. Up to 8: two rows of large icons.
    // More: the narrow screen needs the small set, as the bottom corners of the glass are round.
    if ((count > per_row) && (count <= 8))
        per_row = 4;
    else if ((count > 8) && (screen_w < screen_h))
        icons = openrig_icon_small;

    rows = (count > per_row) ? 2 : 1;
    first_row = (count > per_row) ? per_row : count;
    cell_w = (screen_w - 4) / ((first_row > 4) ? first_row : 4);
    icon_size = icons[0]->header.w;
    row_h = (rows == 2) ? ((icon_size > 40) ? 44 : 40) : FX_AREA_H;

    for (uint8_t index = 0; index < FX_MAX; index++)
    {
        uint8_t row = (index >= first_row) ? 1 : 0;
        uint8_t in_row = row ? (count - first_row) : first_row;
        uint8_t column = row ? (index - first_row) : index;
        lv_coord_t x;
        lv_coord_t y;

        set_hidden(fx_icon[index], index >= count);
        // two rows leave no room for the captions
        set_hidden(fx_label[index], (index >= count) || (rows == 2));
        if (index >= count)
            continue;

        x = ((screen_w - (in_row * cell_w)) / 2) + (column * cell_w);
        y = fx_y + (row * row_h) + ((rows == 1) ? 8 : 0);

        lv_img_set_src(fx_icon[index], icons[active[index]->icon]);
        lv_obj_set_style_img_recolor(fx_icon[index], lv_color_hex(active[index]->color), LV_PART_MAIN);
        lv_obj_set_pos(fx_icon[index], x + ((cell_w - icon_size) / 2), y);
        lv_obj_set_style_text_font(fx_label[index], (cell_w < 54) ? &lv_font_montserrat_12 :
                                   ((cell_w < 58) ? &lv_font_montserrat_14 : &lv_font_montserrat_16),
                                   LV_PART_MAIN);
        lv_obj_set_width(fx_label[index], cell_w);
        lv_obj_set_pos(fx_label[index], x, y + icon_size);
        lv_label_set_text_static(fx_label[index], active[index]->name);
    }
}

static void refresh_stage(void)
{
    char text[32];
    uint8_t bypassed = status.parameter_valid[PARAM_BYPASS] && (status.parameters[PARAM_BYPASS] >= 64);

    lv_label_set_text_fmt(number_label, "%u", (unsigned)status.active_slot + 1);

    if (status.preset_name[0] != 0)
        snprintf(text, sizeof(text), "%s", status.preset_name);
    else
        snprintf(text, sizeof(text), status.presets_known ? "(no name)" : "...");
    set_name(text);

    set_hidden(bypass_label, !bypassed);
    refresh_amp();
    refresh_fx();
}

static void refresh_tuner(void)
{
    uint8_t has_note = status.tuner_active && (status.tuner_note > 0);
    lv_coord_t half = (screen_w - 48) / 2;

    set_hidden(tuner_needle, !has_note);

    if (has_note)
    {
        int cents = status.tuner_cents;
        uint8_t in_tune = abs(cents) <= TUNER_IN_TUNE_CENTS;
        lv_color_t color = lv_color_hex(in_tune ? COLOR_IN_TUNE : COLOR_ACCENT);

        lv_label_set_text_fmt(tuner_note_label, "%s%d", NoteNames[status.tuner_note % 12],
                              (status.tuner_note / 12) - 1);
        lv_label_set_text_fmt(tuner_cents_label, "%s%d cents", (cents > 0) ? "+" : "", cents);

        if (cents > TUNER_RANGE_CENTS)
            cents = TUNER_RANGE_CENTS;
        if (cents < -TUNER_RANGE_CENTS)
            cents = -TUNER_RANGE_CENTS;

        lv_obj_set_x(tuner_needle, (screen_w / 2) + ((cents * half) / TUNER_RANGE_CENTS) - (TUNER_NEEDLE_W / 2));
        lv_obj_set_style_bg_color(tuner_needle, color, LV_PART_MAIN);
        lv_obj_set_style_text_color(tuner_note_label, color, LV_PART_MAIN);
    }
    else
    {
        lv_label_set_text(tuner_note_label, "--");
        lv_label_set_text(tuner_cents_label, "Play a string");
        lv_obj_set_style_text_color(tuner_note_label, lv_color_hex(COLOR_MUTED), LV_PART_MAIN);
    }
}

static void refresh_message(void)
{
    if (!status.connected)
    {
        lv_label_set_text(message_label, "Waiting for pedal");
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
        lv_label_set_text(message_hint_label, "ToneX One");
#else
        lv_label_set_text(message_hint_label, "OpenRig ToneX One");
#endif
    }
    else if (status.hello_status == OPENRIG_HELLO_INCOMPATIBLE)
    {
        lv_label_set_text(message_label, "Not compatible");
        lv_label_set_text(message_hint_label, "Update this controller");
    }
    else if (status.hello_status == OPENRIG_HELLO_TIMEOUT)
    {
        lv_label_set_text(message_label, "No reply");
        lv_label_set_text(message_hint_label, "Pedal needs OpenRig\nfirmware 1.3.46 or newer");
    }
    else
    {
        lv_label_set_text(message_label, "Connecting");
        lv_label_set_text(message_hint_label, "");
    }
}

static void build_stage(void)
{
    uint8_t landscape = screen_w > screen_h;
    lv_coord_t name_y = landscape ? 20 : 58;
    lv_coord_t name_x = landscape ? 84 : 10;

    stage_panel = make_panel(lv_scr_act());
    fx_y = landscape ? 146 : 184;
    amp_y = landscape ? 99 : 137;

    number_label = make_label(stage_panel, &lv_font_montserrat_48, COLOR_ACCENT,
                              landscape ? 10 : 0, landscape ? 34 : 6, landscape ? 74 : screen_w);
    name_label = make_label(stage_panel, &lv_font_montserrat_30, COLOR_TEXT, name_x, name_y,
                            screen_w - name_x - 10);

    for (uint8_t index = 0; index < 2; index++)
    {
        amp_label[index] = make_label(stage_panel, &lv_font_montserrat_16, COLOR_AMP, 10,
                                      amp_y + (index * 20), screen_w - 20);
        lv_label_set_long_mode(amp_label[index], LV_LABEL_LONG_DOT);
        lv_obj_set_height(amp_label[index], lv_font_get_line_height(&lv_font_montserrat_16));
    }

    for (uint8_t index = 0; index < FX_MAX; index++)
    {
        fx_icon[index] = lv_img_create(stage_panel);
        lv_obj_set_style_img_recolor_opa(fx_icon[index], LV_OPA_COVER, LV_PART_MAIN);
        fx_label[index] = make_label(stage_panel, &lv_font_montserrat_12, COLOR_MUTED, 0, 0, 10);
        set_hidden(fx_icon[index], 1);
        set_hidden(fx_label[index], 1);
    }

    bypass_label = make_label(stage_panel, &lv_font_montserrat_14, COLOR_TEXT, landscape ? 14 : 22,
                              landscape ? 84 : 24, 64);
    lv_label_set_text(bypass_label, "BYPASS");
    lv_obj_set_style_bg_color(bypass_label, lv_color_hex(COLOR_BYPASS), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(bypass_label, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(bypass_label, 4, LV_PART_MAIN);
    set_hidden(bypass_label, 1);
}

static void build_tuner(void)
{
    lv_obj_t* line;
    lv_obj_t* center;
    lv_coord_t line_y = (screen_h / 2) + 60;

    tuner_panel = make_panel(lv_scr_act());
    lv_label_set_text(make_label(tuner_panel, &lv_font_montserrat_20, COLOR_MUTED, 0, 24, screen_w), "TUNER");
    tuner_note_label = make_label(tuner_panel, &lv_font_montserrat_48, COLOR_TEXT, 0, (screen_h / 2) - 60, screen_w);
    tuner_cents_label = make_label(tuner_panel, &lv_font_montserrat_24, COLOR_TEXT, 0, (screen_h / 2), screen_w);

    line = lv_obj_create(tuner_panel);
    lv_obj_remove_style_all(line);
    lv_obj_set_pos(line, 24, line_y);
    lv_obj_set_size(line, screen_w - 48, 4);
    lv_obj_set_style_bg_color(line, lv_color_hex(COLOR_LINE), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, LV_PART_MAIN);

    center = lv_obj_create(tuner_panel);
    lv_obj_remove_style_all(center);
    lv_obj_set_pos(center, (screen_w / 2) - 1, line_y - 24);
    lv_obj_set_size(center, 2, 52);
    lv_obj_set_style_bg_color(center, lv_color_hex(COLOR_MUTED), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(center, LV_OPA_COVER, LV_PART_MAIN);

    tuner_needle = lv_obj_create(tuner_panel);
    lv_obj_remove_style_all(tuner_needle);
    lv_obj_set_pos(tuner_needle, 0, line_y - 21);
    lv_obj_set_size(tuner_needle, TUNER_NEEDLE_W, 46);
    lv_obj_set_style_radius(tuner_needle, 3, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(tuner_needle, LV_OPA_COVER, LV_PART_MAIN);
    set_hidden(tuner_panel, 1);
}

void openrig_ui_init(void)
{
    screen_w = lv_disp_get_hor_res(NULL);
    screen_h = lv_disp_get_ver_res(NULL);

    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_hex(COLOR_BG), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(lv_scr_act(), LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_clear_flag(lv_scr_act(), LV_OBJ_FLAG_SCROLLABLE);

    build_stage();

    message_panel = make_panel(lv_scr_act());
    message_label = make_label(message_panel, &lv_font_montserrat_24, COLOR_TEXT, 8, (screen_h / 2) - 34, screen_w - 16);
    message_hint_label = make_label(message_panel, &lv_font_montserrat_16, COLOR_MUTED, 8, (screen_h / 2) + 6, screen_w - 16);

    build_tuner();

    // on top of every page, so the link to the MIDI controller can always be checked
    bt_label = make_label(lv_scr_act(), &lv_font_montserrat_20, COLOR_BT,
                          (screen_w > screen_h) ? 35 : (screen_w - 58), 12, 24);
    lv_label_set_text(bt_label, LV_SYMBOL_BLUETOOTH);
    set_hidden(bt_label, !bt_connected);

    refresh_message();
    initialized = 1;
}

void openrig_ui_set_bt_status(uint8_t connected)
{
    bt_connected = connected;
    if (initialized)
        set_hidden(bt_label, !bt_connected);
}

void openrig_ui_refresh(void)
{
    uint32_t now = now_ms();
    uint8_t ready;

    if (!initialized || ((now - last_refresh_ms) < REFRESH_MS))
        return;
    last_refresh_ms = now;

    if (!openrig_usb_get_status(&status))
    {
        // not available until the first pedal connects
        return;
    }

    // counters change all the time and are not shown
    status.sent_count = 0;
    status.received_count = 0;
    status.transport_error_count = 0;

    ready = status.connected && (status.hello_status == OPENRIG_HELLO_OK);

    // The pedal pushes both lists after every preset change. Ask only when they are missing:
    // after connecting, or if a push was lost.
    if (!ready || (status.blocks_known && status.parameters_known))
    {
        last_request_ms = ready ? now : (now - REQUEST_INTERVAL_MS);
    }
    else if ((now - last_request_ms) >= REQUEST_INTERVAL_MS)
    {
        last_request_ms = now;
        if (!status.blocks_known)
            openrig_usb_request_blocks();
        if (!status.parameters_known)
            openrig_usb_request_parameters();
    }

    if (shown_valid && (memcmp(&status, &shown, sizeof(status)) == 0))
        return;

    set_hidden(message_panel, ready);
    set_hidden(tuner_panel, !(ready && status.tuner_on));

    if (!ready)
        refresh_message();
    else if (status.tuner_on)
        refresh_tuner();
    else
        refresh_stage();

    memcpy(&shown, &status, sizeof(shown));
    shown_valid = 1;
}

#endif
