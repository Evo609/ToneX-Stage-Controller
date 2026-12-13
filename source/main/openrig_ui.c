/*
 Copyright (C) 2026  Greg Smith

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

#include "openrig_usb.h"

#define OPENRIG_UI_REFRESH_MS       40
#define OPENRIG_UI_COLOR_BG         0x0E1116
#define OPENRIG_UI_COLOR_PANEL      0x1A1F27
#define OPENRIG_UI_COLOR_ACCENT     0xF2C14E
#define OPENRIG_UI_COLOR_MUTED      0x8A96A3
#define OPENRIG_UI_COLOR_IN_TUNE    0x3DDC84
#define OPENRIG_UI_METER_X          100
#define OPENRIG_UI_METER_WIDTH      600
#define OPENRIG_UI_METER_Y          300
#define OPENRIG_UI_NEEDLE_WIDTH     10
#define OPENRIG_UI_CENTS_RANGE      50
#define OPENRIG_UI_IN_TUNE_CENTS    3

static const char* const note_name[12] =
{
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};

static lv_obj_t* preset_number_label;
static lv_obj_t* preset_name_label;
static lv_obj_t* status_label;
static lv_obj_t* tuner_panel;
static lv_obj_t* tuner_note_label;
static lv_obj_t* tuner_cents_label;
static lv_obj_t* tuner_needle;
static uint32_t last_refresh_ms;
static uint8_t initialized;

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
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_text_align(label, align, LV_PART_MAIN);
    lv_label_set_text(label, "");
    return label;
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

static void openrig_ui_tuner_tapped(lv_event_t* event)
{
    (void)event;
    openrig_usb_set_tuner(0);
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

void openrig_ui_init(void)
{
    lv_obj_t* screen = lv_obj_create(NULL);
    lv_obj_t* badge;
    lv_obj_t* label;

    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, lv_color_hex(OPENRIG_UI_COLOR_BG), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);

    badge = openrig_ui_box(screen, 40, 120, 200, 200, OPENRIG_UI_COLOR_PANEL, 24);
    label = openrig_ui_label(badge, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 0, 30, 200,
                             LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(label, "PRESET");
    preset_number_label = openrig_ui_label(badge, &lv_font_montserrat_48, OPENRIG_UI_COLOR_ACCENT, 0, 80,
                                           200, LV_TEXT_ALIGN_CENTER);

    preset_name_label = openrig_ui_label(screen, &lv_font_montserrat_48, 0xFFFFFF, 280, 150, 490,
                                         LV_TEXT_ALIGN_LEFT);

    status_label = openrig_ui_label(screen, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 40, 430, 400,
                                    LV_TEXT_ALIGN_LEFT);
    label = openrig_ui_label(screen, &lv_font_montserrat_20, OPENRIG_UI_COLOR_MUTED, 400, 430, 360,
                             LV_TEXT_ALIGN_RIGHT);
    lv_label_set_text(label, "FS1 prev  |  FS2 next  |  hold FS2: tuner");

    openrig_ui_create_tuner(screen);

    lv_scr_load(screen);
    memset(&shown, 0, sizeof(shown));
    shown_valid = 0;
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

static void openrig_ui_refresh_stage(const OpenRigStatus* status)
{
    char text[64];
    uint8_t ready = status->connected && (status->hello_status == OPENRIG_HELLO_OK);

    if (!shown_valid || (status->connected != shown.connected) || (status->hello_status != shown.hello_status) ||
        (status->firmware_patch != shown.firmware_patch))
    {
        openrig_ui_status_text(status, text, sizeof(text));
        lv_label_set_text(status_label, text);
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
        if (!ready)
            lv_label_set_text(preset_name_label, "");
        else if (status->preset_name[0] != 0)
            lv_label_set_text(preset_name_label, status->preset_name);
        else
            lv_label_set_text(preset_name_label, status->presets_known ? "(unnamed)" : "");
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

    if (shown_valid && shown.tuner_on && (has_note == (shown.tuner_active && (shown.tuner_note > 0))) &&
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

        lv_obj_set_x(tuner_needle, OPENRIG_UI_METER_X + (OPENRIG_UI_METER_WIDTH / 2) - (OPENRIG_UI_NEEDLE_WIDTH / 2) +
                     ((clamped * (OPENRIG_UI_METER_WIDTH / 2)) / OPENRIG_UI_CENTS_RANGE));
        lv_obj_set_style_bg_color(tuner_needle, lv_color_hex(in_tune ? OPENRIG_UI_COLOR_IN_TUNE : OPENRIG_UI_COLOR_ACCENT),
                                  LV_PART_MAIN);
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
    openrig_ui_refresh_tuner(&status);
    openrig_ui_refresh_stage(&status);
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
