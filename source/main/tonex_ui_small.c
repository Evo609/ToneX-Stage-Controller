/*
 The screen of the ToneX Stage Controller on a small display without touch (Waveshare 1.69" in landscape,
 280 x 240). The layout of the official TonexOneController screen for this display: the preset number, the
 preset name on a large card, the tempo and the effects in a row at the bottom. In the colours and fonts of the
 4.3B Stage.
 Based on TonexOneController by Greg Smith and the port by buzzyc.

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

#if CONFIG_TONEX_CONTROLLER_OPENRIG_CONTROLLER && CONFIG_TONEX_CONTROLLER_DISPLAY_SMALL && CONFIG_TONEX_CONTROLLER_IK_STAGE

#include "openrig_ui.h"

#include <stdio.h>
#include <string.h>

#include "esp_timer.h"
#include "lvgl.h"

#include "openrig_icons.h"
#include "openrig_skins.h"
#include "openrig_usb.h"
#include "wifi_config.h"

LV_FONT_DECLARE(openrig_bold_52);
LV_FONT_DECLARE(openrig_bold_36);
LV_FONT_DECLARE(openrig_bold_28);
LV_FONT_DECLARE(openrig_bold_22);
LV_FONT_DECLARE(openrig_bold_18);

#define REFRESH_MS              40

// the colours of the 4.3B Stage
#define COLOR_BG                0x000000
#define COLOR_TEXT              0xFFFFFF
#define COLOR_MUTED             0x8A8178
#define COLOR_ACCENT            0xE8743B
#define COLOR_CARD              0x15110E
#define COLOR_CARD_LINE         0x2E2620
#define COLOR_TILE_OFF          0x0B0A09
#define COLOR_BEAT_OFF          0x3A3530
#define COLOR_ICON_OFF          0x5E564E       // an effect that is off: grey, but still clear
#define COLOR_BYPASS            0xD83A3A
#define COLOR_BT                0x4DA3FF
#define COLOR_WIFI_ON           0x3CCF6E       // a phone is connected
#define COLOR_WIFI_WAIT         0xB8B2A8       // on, waiting for a phone

#define CATEGORY_AMP            32
#define CATEGORY_CAB            33
#define BLOCK_FLAG_ON           0x01
#define PARAM_BYPASS            19
#define PARAM_BPM               27

// the glass has round corners: nothing goes into them
#define NAME_X                  10
#define NAME_Y                  70
#define NAME_W                  260
#define NAME_H                  100
#define FX_Y                    178
#define FX_W                    34
#define FX_H                    40
#define FX_STEP                 36
#define FX_COUNT                7
#define BEAT_MS                 90

// the row of the official screen: always the same places, lit when on
static const struct
{
    uint8_t category;
    uint8_t icon;
    uint32_t color;
} FxDef[FX_COUNT] =
{
    { 1,            OPENRIG_ICON_GATE,   0x9AA5B1 },
    { 2,            OPENRIG_ICON_COMP,   0x2EC4B6 },
    { 6,            OPENRIG_ICON_MOD1,   0xB46CFF },
    { 9,            OPENRIG_ICON_DELAY,  0x2FA8FF },
    { 10,           OPENRIG_ICON_REVERB, 0x5B7CFF },
    { CATEGORY_AMP, OPENRIG_ICON_AMP,    COLOR_ACCENT },
    { CATEGORY_CAB, OPENRIG_ICON_CAB,    0xC08A5B },
};

static lv_coord_t screen_w;
static lv_coord_t screen_h;
static uint8_t initialized;
static uint8_t bt_connected;
static uint8_t shown_valid;
static uint32_t last_refresh_ms;
static uint32_t beat_start_ms;
static uint8_t beat_lit;
static OpenRigStatus status;
static OpenRigStatus shown;

static lv_obj_t* stage_panel;
static lv_obj_t* message_panel;
static lv_obj_t* message_label;
static lv_obj_t* message_hint_label;
static lv_obj_t* number_label;
static lv_obj_t* count_label;
static lv_obj_t* name_label;
static lv_obj_t* bypass_label;
static lv_obj_t* bt_label;
static lv_obj_t* wifi_label;
static uint8_t wifi_shown = 0xFF;
static lv_obj_t* beat_dot;
static lv_obj_t* bpm_label;
static lv_obj_t* fx_tile[FX_COUNT];
static lv_obj_t* fx_icon[FX_COUNT];
static lv_obj_t* fx_bar[FX_COUNT];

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

static lv_obj_t* make_box(lv_obj_t* parent, lv_coord_t x, lv_coord_t y, lv_coord_t w, lv_coord_t h, uint32_t color)
{
    lv_obj_t* box = lv_obj_create(parent);

    lv_obj_remove_style_all(box);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, w, h);
    lv_obj_set_style_bg_color(box, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return box;
}

static lv_obj_t* make_label(lv_obj_t* parent, const lv_font_t* font, uint32_t color, lv_coord_t x, lv_coord_t y,
                            lv_coord_t w, lv_text_align_t align)
{
    lv_obj_t* label = lv_label_create(parent);

    lv_obj_set_pos(label, x, y);
    lv_obj_set_width(label, w);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_text_align(label, align, LV_PART_MAIN);
    lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
    lv_label_set_text(label, "");
    return label;
}

static void build_stage(void)
{
    lv_obj_t* card;
    lv_coord_t x0 = (screen_w - (FX_COUNT * FX_STEP) + (FX_STEP - FX_W)) / 2;

    stage_panel = make_box(lv_scr_act(), 0, 0, screen_w, screen_h, COLOR_BG);

    // the number, large, as on the official screen, in the orange of the 4.3B
    number_label = make_label(stage_panel, &openrig_bold_52, COLOR_ACCENT, 18, 8, LV_SIZE_CONTENT, LV_TEXT_ALIGN_LEFT);
    count_label = make_label(stage_panel, &lv_font_montserrat_14, COLOR_MUTED, 120, 44, 60, LV_TEXT_ALIGN_LEFT);

    // the tempo: a dot that lights on the beat, and the BPM
    beat_dot = make_box(stage_panel, 184, 22, 10, 10, COLOR_BEAT_OFF);
    lv_obj_set_style_radius(beat_dot, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    bpm_label = make_label(stage_panel, &lv_font_montserrat_14, COLOR_MUTED, 198, 18, 70, LV_TEXT_ALIGN_LEFT);

    bypass_label = make_label(stage_panel, &lv_font_montserrat_12, COLOR_TEXT, 178, 44, 64, LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(bypass_label, "BYPASS");
    lv_obj_set_style_bg_color(bypass_label, lv_color_hex(COLOR_BYPASS), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(bypass_label, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(bypass_label, 4, LV_PART_MAIN);
    set_hidden(bypass_label, 1);

    // the name on its card
    card = make_box(stage_panel, NAME_X, NAME_Y, NAME_W, NAME_H, COLOR_CARD);
    lv_obj_set_style_radius(card, 10, LV_PART_MAIN);
    lv_obj_set_style_border_color(card, lv_color_hex(COLOR_CARD_LINE), LV_PART_MAIN);
    lv_obj_set_style_border_width(card, 1, LV_PART_MAIN);
    name_label = make_label(card, &openrig_bold_36, COLOR_TEXT, 8, 0, NAME_W - 16, LV_TEXT_ALIGN_CENTER);
    lv_label_set_long_mode(name_label, LV_LABEL_LONG_DOT);

    // the effects
    for (uint8_t index = 0; index < FX_COUNT; index++)
    {
        fx_tile[index] = make_box(stage_panel, x0 + (index * FX_STEP), FX_Y, FX_W, FX_H, COLOR_TILE_OFF);
        lv_obj_set_style_radius(fx_tile[index], 6, LV_PART_MAIN);
        lv_obj_set_style_border_width(fx_tile[index], 1, LV_PART_MAIN);
        fx_icon[index] = lv_img_create(fx_tile[index]);
        lv_img_set_src(fx_icon[index], openrig_icon_small[FxDef[index].icon]);
        lv_obj_set_style_img_recolor_opa(fx_icon[index], LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_align(fx_icon[index], LV_ALIGN_CENTER, 0, -3);
        // the coloured line under a lit effect, inside the round corners (no clipping layer)
        fx_bar[index] = make_box(fx_tile[index], 5, FX_H - 4, FX_W - 10, 3, FxDef[index].color);
        lv_obj_set_style_radius(fx_bar[index], 1, LV_PART_MAIN);
    }
}

// the largest font that shows the whole name on at most two lines
static void refresh_name(const char* name)
{
    static const lv_font_t* const fonts[] = { &openrig_bold_36, &openrig_bold_28, &openrig_bold_22, &openrig_bold_18 };
    const lv_font_t* font = fonts[3];
    lv_point_t size;

    for (uint8_t index = 0; index < 4; index++)
    {
        lv_txt_get_size(&size, name, fonts[index], 0, 0, NAME_W - 16, LV_TEXT_FLAG_NONE);
        if (size.y <= (2 * lv_font_get_line_height(fonts[index])))
        {
            font = fonts[index];
            break;
        }
    }
    lv_txt_get_size(&size, name, font, 0, 0, NAME_W - 16, LV_TEXT_FLAG_NONE);
    if (size.y > (2 * lv_font_get_line_height(font)))
        size.y = 2 * lv_font_get_line_height(font);
    lv_obj_set_style_text_font(name_label, font, LV_PART_MAIN);
    lv_obj_set_height(name_label, size.y);
    lv_obj_set_y(name_label, (NAME_H - size.y) / 2);
    lv_label_set_text(name_label, name);
}

static void refresh_stage(void)
{
    lv_label_set_text_fmt(number_label, "%02u", (unsigned)(status.active_slot + 1));
    lv_label_set_text_fmt(count_label, "/ %u", (unsigned)OPENRIG_PRESET_COUNT);
    // just after the number, on its base line
    lv_obj_update_layout(number_label);
    lv_obj_set_x(count_label, lv_obj_get_x(number_label) + lv_obj_get_width(number_label) + 6);
    refresh_name(status.preset_name[0] ? status.preset_name : "Preset");
    set_hidden(bypass_label, !(status.parameter_valid[PARAM_BYPASS] && (status.parameters[PARAM_BYPASS] >= 64)));
    if (status.parameter_valid[PARAM_BPM])
        lv_label_set_text_fmt(bpm_label, "%u BPM", 40 + (((unsigned)status.parameters[PARAM_BPM] * 200 + 63) / 127));
    else
        lv_label_set_text(bpm_label, "");

    for (uint8_t index = 0; index < FX_COUNT; index++)
    {
        uint8_t on = 0;
        uint8_t found = 0;

        for (uint8_t block = 0; (block < OPENRIG_BLOCK_COUNT) && status.blocks_known; block++)
        {
            if (status.block[block].category == FxDef[index].category)
            {
                found = 1;
                on = (status.block[block].flags & BLOCK_FLAG_ON) != 0;
                break;
            }
        }
        lv_obj_set_style_bg_color(fx_tile[index], lv_color_hex(on ? COLOR_CARD : COLOR_TILE_OFF), LV_PART_MAIN);
        lv_obj_set_style_border_color(fx_tile[index], lv_color_hex(on ? FxDef[index].color : COLOR_CARD_LINE), LV_PART_MAIN);
        lv_obj_set_style_border_opa(fx_tile[index], on ? LV_OPA_50 : LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_img_recolor(fx_icon[index], lv_color_hex(on ? FxDef[index].color : COLOR_ICON_OFF), LV_PART_MAIN);
        set_hidden(fx_bar[index], !on);
        set_hidden(fx_tile[index], !found && status.blocks_known);
    }
}

// the dot lights for a moment on every beat of the tempo
static void refresh_beat(uint32_t now)
{
    uint32_t period;
    uint8_t lit;

    if (!status.parameter_valid[PARAM_BPM])
        return;
    period = 60000 / (40 + (((uint32_t)status.parameters[PARAM_BPM] * 200 + 63) / 127));
    lit = ((now - beat_start_ms) % period) < BEAT_MS;
    if (lit != beat_lit)
    {
        beat_lit = lit;
        lv_obj_set_style_bg_color(beat_dot, lv_color_hex(lit ? COLOR_ACCENT : COLOR_BEAT_OFF), LV_PART_MAIN);
    }
}

static void refresh_message(void)
{
    lv_label_set_text(message_label, status.connected ? "Reading presets" : "Waiting for pedal");
    lv_label_set_text(message_hint_label, "ToneX One");
}

void openrig_ui_init(void)
{
    screen_w = lv_disp_get_hor_res(NULL);
    screen_h = lv_disp_get_ver_res(NULL);

    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_hex(COLOR_BG), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(lv_scr_act(), LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_clear_flag(lv_scr_act(), LV_OBJ_FLAG_SCROLLABLE);

    // the settings of the controller (button actions and the like): read them before anything uses them
    openrig_skins_init();
    build_stage();

    message_panel = make_box(lv_scr_act(), 0, 0, screen_w, screen_h, COLOR_BG);
    message_label = make_label(message_panel, &openrig_bold_22, COLOR_TEXT, 8, (screen_h / 2) - 30, screen_w - 16,
                               LV_TEXT_ALIGN_CENTER);
    message_hint_label = make_label(message_panel, &lv_font_montserrat_16, COLOR_ACCENT, 8, (screen_h / 2) + 6,
                                    screen_w - 16, LV_TEXT_ALIGN_CENTER);

    // on top of every page, so the link to the MIDI controller can always be checked
    bt_label = make_label(lv_scr_act(), &lv_font_montserrat_16, COLOR_BT, 250, 42, 20, LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(bt_label, LV_SYMBOL_BLUETOOTH);
    set_hidden(bt_label, !bt_connected);
    // grey: off, white: waiting for a phone, green: a phone is connected; both switches held 3 s switch it
    wifi_label = make_label(lv_scr_act(), &lv_font_montserrat_16, COLOR_ICON_OFF, 226, 42, 22, LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(wifi_label, LV_SYMBOL_WIFI);

    refresh_message();
    initialized = 1;
}

void openrig_ui_set_bt_status(uint8_t connected)
{
    bt_connected = connected;
    if (initialized)
        set_hidden(bt_label, !bt_connected);
}

static void refresh_wifi(void)
{
    uint8_t state = wifi_config_state();

    if (state == wifi_shown)
        return;
    wifi_shown = state;
    lv_obj_set_style_text_color(wifi_label, lv_color_hex((state == WIFI_STATE_CONNECTED) ? COLOR_WIFI_ON :
                                                         (state == WIFI_STATE_ON) ? COLOR_WIFI_WAIT : COLOR_ICON_OFF),
                                LV_PART_MAIN);
}

void openrig_ui_refresh(void)
{
    uint32_t now = now_ms();
    uint8_t ready;

    if (initialized)
        refresh_wifi();

    if (!initialized || ((now - last_refresh_ms) < REFRESH_MS))
        return;
    last_refresh_ms = now;

    // settings changed in the phone panel are written from here: it has the stack for it
    openrig_settings_save();

    if (!openrig_usb_get_status(&status))
        return;
    status.sent_count = 0;
    status.received_count = 0;
    status.transport_error_count = 0;

    ready = status.connected && (status.hello_status == OPENRIG_HELLO_OK);
    if (ready)
        refresh_beat(now);
    if (shown_valid && (memcmp(&status, &shown, sizeof(status)) == 0))
        return;

    // a new tempo starts its beat now
    if (!shown_valid || (status.parameters[PARAM_BPM] != shown.parameters[PARAM_BPM]))
        beat_start_ms = now;

    set_hidden(message_panel, ready);
    if (ready)
        refresh_stage();
    else
        refresh_message();

    shown = status;
    shown_valid = 1;
}

#endif
