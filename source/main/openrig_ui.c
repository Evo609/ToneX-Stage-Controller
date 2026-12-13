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
#include <string.h>

#include "esp_timer.h"
#include "lvgl.h"

#include "openrig_catalog.h"
#include "openrig_usb.h"

#define OPENRIG_UI_REFRESH_MS                100
#define OPENRIG_UI_CARD_WIDTH               108
#define OPENRIG_UI_CARD_HEIGHT              150
#define OPENRIG_UI_CARD_GAP                 6

typedef struct
{
    lv_obj_t* card;
    lv_obj_t* enable_button;
    lv_obj_t* state_label;
    lv_obj_t* slot_label;
    lv_obj_t* model_label;
    lv_obj_t* values_label;
} OpenRigBlockCard;

static const char* const parameter_name[OPENRIG_PARAMETER_COUNT] =
{
    [14] = "Gain",
    [15] = "Bass",
    [16] = "Mid",
    [17] = "Treble",
    [18] = "Volume",
    [19] = "Bypass",
    [20] = "Output routing",
    [21] = "Preset colour",
    [22] = "USB reamp",
    [23] = "Volume follows the knob",
    [24] = "Headphone boost",
    [25] = "Input trim",
    [26] = "Footswitch mode",
    [27] = "A/B preset A",
    [28] = "A/B preset B",
    [29] = "Trails",
    [30] = "Tuner",
    [31] = "Tuner 3-second hold",
    [32] = "Mute while tuning",
    [33] = "Audio Freeze trigger",
    [34] = "3-second hold does",
    [35] = "Pedalboard focus",
    [36] = "Delay Kill Dry",
    [37] = "USB output",
    [38] = "Headphones / line out",
    [39] = "USB output per preset",
    [40] = "Headphones per preset",
    [41] = "Mix in computer playback",
};

static lv_obj_t* screen;
static lv_obj_t* preset_label;
static lv_obj_t* bank_label;
static lv_obj_t* connection_label;
static lv_obj_t* tuner_label;
static lv_obj_t* block_editor;
static lv_obj_t* block_editor_title;
static lv_obj_t* block_editor_label[OPENRIG_BLOCK_PARAMETER_COUNT];
static lv_obj_t* block_editor_slider[OPENRIG_BLOCK_PARAMETER_COUNT];
static lv_obj_t* global_editor;
static lv_obj_t* global_dropdown;
static lv_obj_t* global_selected_label;
static lv_obj_t* global_value_label;
static lv_obj_t* global_slider;
static lv_obj_t* diagnostic_panel;
static lv_obj_t* diagnostic_label;
static lv_obj_t* tuner_panel;
static lv_obj_t* tuner_note_large;
static lv_obj_t* tuner_cents_label;
static lv_obj_t* tuner_status_label;
static OpenRigBlockCard block_card[OPENRIG_BLOCK_COUNT];
static OpenRigBlock displayed_block[OPENRIG_BLOCK_COUNT];
static uint8_t editor_block;
static uint32_t last_refresh_ms;
static uint8_t updating_sliders;
static uint8_t initialized;
static uint8_t blocks_initialized;
static uint8_t last_active_slot = 0xFF;
static char last_preset_name[OPENRIG_PRESET_NAME_LENGTH];
static uint8_t selected_global_parameter = OPENRIG_FIRST_PARAMETER_ID;
static char global_options_text[1600];

static uint32_t openrig_ui_now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000U);
}

static void openrig_ui_hide_parent(lv_event_t* event)
{
    lv_obj_add_flag(lv_event_get_user_data(event), LV_OBJ_FLAG_HIDDEN);
}

static void openrig_ui_previous(lv_event_t* event)
{
    (void)event;
    openrig_usb_select_relative(-1);
}

static void openrig_ui_next(lv_event_t* event)
{
    (void)event;
    openrig_usb_select_relative(1);
}

static void openrig_ui_toggle_tuner(lv_event_t* event)
{
    (void)event;
    openrig_usb_toggle_tuner();
}

static void openrig_ui_show_panel(lv_event_t* event)
{
    lv_obj_t* panel = lv_event_get_user_data(event);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(panel);
}

static void openrig_ui_toggle_block(lv_event_t* event)
{
    uint8_t block = (uint8_t)(uintptr_t)lv_event_get_user_data(event);
    OpenRigSnapshot snapshot;

    openrig_usb_get_snapshot(&snapshot);
    openrig_usb_set_block_enabled(block, (snapshot.protocol.block[block].flags & 1U) == 0);
}

static void openrig_ui_card_clicked(lv_event_t* event)
{
    uint8_t block = (uint8_t)(uintptr_t)lv_event_get_user_data(event);
    OpenRigSnapshot snapshot;

    openrig_usb_get_snapshot(&snapshot);
    openrig_usb_set_block_enabled(block, (snapshot.protocol.block[block].flags & 1U) == 0);
}

static void openrig_ui_open_block_editor(lv_event_t* event)
{
    editor_block = (uint8_t)(uintptr_t)lv_event_get_user_data(event);
    lv_obj_clear_flag(block_editor, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(block_editor);
    last_refresh_ms = 0;
}

static void openrig_ui_block_parameter_changed(lv_event_t* event)
{
    uint8_t parameter = (uint8_t)(uintptr_t)lv_event_get_user_data(event);

    if (!updating_sliders)
    {
        openrig_usb_set_block_parameter(editor_block, parameter,
                                        (uint8_t)lv_slider_get_value(lv_event_get_target(event)));
    }
}

static void openrig_ui_global_parameter_changed(lv_event_t* event)
{
    if (!updating_sliders)
    {
        openrig_usb_set_parameter(selected_global_parameter,
                                  (uint8_t)lv_slider_get_value(lv_event_get_target(event)));
    }
}

static void openrig_ui_global_parameter_selected(lv_event_t* event)
{
    selected_global_parameter = OPENRIG_FIRST_PARAMETER_ID +
                                (uint8_t)lv_dropdown_get_selected(lv_event_get_target(event));
    last_refresh_ms = 0;
}

static lv_obj_t* openrig_ui_button(lv_obj_t* parent, const char* text, lv_coord_t x, lv_coord_t y,
                                   lv_coord_t width, lv_coord_t height, lv_event_cb_t callback,
                                   void* user_data)
{
    lv_obj_t* button = lv_btn_create(parent);
    lv_obj_t* label = lv_label_create(button);

    lv_obj_set_pos(button, x, y);
    lv_obj_set_size(button, width, height);
    lv_obj_set_style_radius(button, 6, LV_PART_MAIN);
    lv_label_set_text(label, text);
    lv_obj_center(label);
    if (callback != NULL)
        lv_obj_add_event_cb(button, callback, LV_EVENT_CLICKED, user_data);
    return button;
}

static lv_obj_t* openrig_ui_label(lv_obj_t* parent, const char* text, lv_coord_t x, lv_coord_t y,
                                  lv_coord_t width, lv_coord_t height, const lv_font_t* font,
                                  lv_color_t color)
{
    lv_obj_t* label = lv_label_create(parent);

    lv_obj_set_pos(label, x, y);
    lv_obj_set_size(label, width, height);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, color, LV_PART_MAIN);
    lv_obj_clear_flag(label, LV_OBJ_FLAG_SCROLLABLE);
    return label;
}

static lv_obj_t* openrig_ui_panel(lv_obj_t* parent, lv_coord_t x, lv_coord_t y,
                                  lv_coord_t width, lv_coord_t height)
{
    lv_obj_t* panel = lv_obj_create(parent);
    lv_obj_set_pos(panel, x, y);
    lv_obj_set_size(panel, width, height);
    lv_obj_set_style_bg_color(panel, lv_color_hex(0x20242A), LV_PART_MAIN);
    lv_obj_set_style_border_color(panel, lv_color_hex(0x596A78), LV_PART_MAIN);
    lv_obj_set_style_border_width(panel, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(panel, 8, LV_PART_MAIN);
    lv_obj_add_flag(panel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    return panel;
}

static void openrig_ui_set_text_if_changed(lv_obj_t* label, const char* text)
{
    if ((label != NULL) && (strcmp(lv_label_get_text(label), text) != 0))
        lv_label_set_text(label, text);
}

static void openrig_ui_create_block_cards(void)
{
    for (uint8_t block = 0; block < OPENRIG_BLOCK_COUNT; block++)
    {
        uint8_t column = block % 7;
        uint8_t row = block / 7;
        lv_coord_t x = (lv_coord_t)(2 + column * (OPENRIG_UI_CARD_WIDTH + OPENRIG_UI_CARD_GAP));
        lv_coord_t y = (lv_coord_t)(83 + row * (OPENRIG_UI_CARD_HEIGHT + 7));
        OpenRigBlockCard* card = &block_card[block];

        card->card = lv_obj_create(screen);
        lv_obj_set_pos(card->card, x, y);
        lv_obj_set_size(card->card, OPENRIG_UI_CARD_WIDTH, OPENRIG_UI_CARD_HEIGHT);
        lv_obj_set_style_radius(card->card, 7, LV_PART_MAIN);
        lv_obj_set_style_bg_color(card->card, lv_color_hex(0x252B31), LV_PART_MAIN);
        lv_obj_set_style_border_width(card->card, 2, LV_PART_MAIN);
        lv_obj_set_style_pad_all(card->card, 4, LV_PART_MAIN);
        lv_obj_add_flag(card->card, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(card->card, openrig_ui_card_clicked, LV_EVENT_CLICKED,
                            (void*)(uintptr_t)block);
        lv_obj_clear_flag(card->card, LV_OBJ_FLAG_SCROLLABLE);

        card->slot_label = openrig_ui_label(card->card, openrig_catalog_block_slot(block), 2, 1,
                                            100, 18, &lv_font_montserrat_20, lv_color_hex(0xF2C14E));
        card->enable_button = openrig_ui_button(card->card, "OFF", 2, 23, 46, 25,
                                                 openrig_ui_toggle_block, (void*)(uintptr_t)block);
        card->state_label = openrig_ui_label(card->card, "Waiting", 49, 27, 54, 20,
                                             &lv_font_montserrat_20, lv_color_hex(0xA0A8B0));
        card->model_label = openrig_ui_label(card->card, "No state", 2, 52, 100, 52,
                                             &lv_font_montserrat_20, lv_color_white());
        lv_label_set_long_mode(card->model_label, LV_LABEL_LONG_DOT);
        card->values_label = openrig_ui_label(card->card, "P1 -  P2 -\nP3 -  P4 -", 2, 103,
                                              100, 27, &lv_font_montserrat_20, lv_color_hex(0xD0D5DA));
        openrig_ui_button(card->card, "Edit", 53, 127, 47, 20, openrig_ui_open_block_editor,
                          (void*)(uintptr_t)block);
    }
}

static void openrig_ui_create_block_editor(void)
{
    block_editor = openrig_ui_panel(screen, 100, 65, 600, 345);
    block_editor_title = openrig_ui_label(block_editor, "Block", 12, 8, 500, 30,
                                          &lv_font_montserrat_30, lv_color_hex(0xF2C14E));
    openrig_ui_button(block_editor, "Close", 510, 7, 76, 34, openrig_ui_hide_parent, block_editor);

    for (uint8_t parameter = 0; parameter < OPENRIG_BLOCK_PARAMETER_COUNT; parameter++)
    {
        lv_coord_t y = (lv_coord_t)(55 + parameter * 68);
        block_editor_label[parameter] = openrig_ui_label(block_editor, "Param", 16, y, 220, 24,
                                                         &lv_font_montserrat_20, lv_color_white());
        block_editor_slider[parameter] = lv_slider_create(block_editor);
        lv_obj_set_pos(block_editor_slider[parameter], 250, y + 2);
        lv_obj_set_size(block_editor_slider[parameter], 300, 20);
        lv_slider_set_range(block_editor_slider[parameter], 0, 127);
        lv_obj_add_event_cb(block_editor_slider[parameter], openrig_ui_block_parameter_changed,
                            LV_EVENT_VALUE_CHANGED, (void*)(uintptr_t)parameter);
    }
}

static void openrig_ui_create_global_editor(void)
{
    global_editor = openrig_ui_panel(screen, 35, 55, 730, 390);
    openrig_ui_label(global_editor, "OpenRig pedal parameters", 14, 8, 570, 30,
                     &lv_font_montserrat_30, lv_color_hex(0xF2C14E));
    openrig_ui_button(global_editor, "Close", 638, 6, 76, 34, openrig_ui_hide_parent, global_editor);

    global_dropdown = lv_dropdown_create(global_editor);
    lv_obj_set_pos(global_dropdown, 20, 60);
    lv_obj_set_size(global_dropdown, 500, 52);
    lv_obj_set_style_text_font(global_dropdown, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_add_event_cb(global_dropdown, openrig_ui_global_parameter_selected,
                        LV_EVENT_VALUE_CHANGED, NULL);

    global_value_label = openrig_ui_label(global_editor, "--", 545, 65, 145, 44,
                                          &lv_font_montserrat_34, lv_color_hex(0xF2C14E));
    lv_obj_set_style_text_align(global_value_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    global_selected_label = openrig_ui_label(global_editor, parameter_name[selected_global_parameter],
                                             30, 135, 670, 42, &lv_font_montserrat_34,
                                             lv_color_white());
    lv_obj_set_style_text_align(global_selected_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);

    global_slider = lv_slider_create(global_editor);
    lv_obj_set_pos(global_slider, 35, 215);
    lv_obj_set_size(global_slider, 660, 30);
    lv_slider_set_range(global_slider, 0, 127);
    lv_obj_add_event_cb(global_slider, openrig_ui_global_parameter_changed,
                        LV_EVENT_VALUE_CHANGED, NULL);
    openrig_ui_label(global_editor, "0", 30, 260, 40, 24,
                     &lv_font_montserrat_20, lv_color_hex(0x8FA3B5));
    openrig_ui_label(global_editor, "127", 650, 260, 55, 24,
                     &lv_font_montserrat_20, lv_color_hex(0x8FA3B5));
    openrig_ui_label(global_editor,
                     "Select a parameter above, then drag the full-width slider. Final value is sent automatically.",
                     35, 300, 660, 58, &lv_font_montserrat_20, lv_color_hex(0xAAB3BB));
}

static void openrig_ui_create_diagnostics(void)
{
    diagnostic_panel = openrig_ui_panel(screen, 18, 52, 764, 396);
    openrig_ui_label(diagnostic_panel, "OpenRig diagnostics", 14, 8, 500, 30,
                     &lv_font_montserrat_30, lv_color_hex(0xF2C14E));
    openrig_ui_button(diagnostic_panel, "Close", 672, 6, 76, 34, openrig_ui_hide_parent, diagnostic_panel);
    diagnostic_label = lv_label_create(diagnostic_panel);
    lv_obj_set_pos(diagnostic_label, 14, 48);
    lv_obj_set_size(diagnostic_label, 734, 332);
    lv_obj_set_style_text_font(diagnostic_label, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(diagnostic_label, lv_color_white(), LV_PART_MAIN);
}

static void openrig_ui_create_tuner(void)
{
    tuner_panel = openrig_ui_panel(screen, 0, 0, 800, 480);
    tuner_note_large = openrig_ui_label(tuner_panel, "--", 50, 80, 700, 100,
                                        &lv_font_montserrat_48, lv_color_hex(0xF2C14E));
    lv_obj_set_style_text_align(tuner_note_large, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    tuner_cents_label = openrig_ui_label(tuner_panel, "0 cents", 50, 200, 700, 70,
                                         &lv_font_montserrat_40, lv_color_white());
    lv_obj_set_style_text_align(tuner_cents_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    tuner_status_label = openrig_ui_label(tuner_panel, "Waiting for note", 50, 300, 700, 36,
                                          &lv_font_montserrat_20, lv_color_hex(0x8FA3B5));
    lv_obj_set_style_text_align(tuner_status_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    openrig_ui_button(tuner_panel, "Tuner Off", 310, 390, 180, 48, openrig_ui_toggle_tuner, NULL);
}

void openrig_ui_init(void)
{
    screen = lv_obj_create(NULL);
    if (screen == NULL)
        return;

    lv_obj_set_size(screen, 800, 480);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x111418), LV_PART_MAIN);
    lv_obj_set_style_pad_all(screen, 0, LV_PART_MAIN);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    preset_label = openrig_ui_label(screen, "OpenRig Stage - waiting for pedal", 8, 3, 500, 32,
                                    &lv_font_montserrat_30, lv_color_hex(0xF2C14E));
    bank_label = openrig_ui_label(screen, "Bank - / Preset -", 515, 8, 190, 24,
                                  &lv_font_montserrat_20, lv_color_white());
    openrig_ui_button(screen, "<", 707, 4, 42, 34, openrig_ui_previous, NULL);
    openrig_ui_button(screen, ">", 752, 4, 42, 34, openrig_ui_next, NULL);

    connection_label = openrig_ui_label(screen,
        "POWER: 9V only to Polar. USB-C Polar -> ToneX supplies VBUS. Do not add another USB/VBUS source.",
        8, 39, 784, 28, &lv_font_montserrat_20, lv_color_hex(0xFFB347));

    openrig_ui_create_block_cards();

    tuner_label = openrig_ui_label(screen, "Tuner: off", 8, 448, 300, 26,
                                   &lv_font_montserrat_20, lv_color_white());
    openrig_ui_button(screen, "Tuner", 316, 438, 76, 38, openrig_ui_toggle_tuner, NULL);

    openrig_ui_create_block_editor();
    openrig_ui_create_global_editor();
    openrig_ui_create_diagnostics();
    openrig_ui_create_tuner();

    openrig_ui_button(screen, "Diagnostics", 402, 438, 120, 38, openrig_ui_show_panel, diagnostic_panel);
    openrig_ui_label(screen, "Tap block state; Edit opens 4-parameter controls", 620, 447, 172, 24,
                     &lv_font_montserrat_20, lv_color_hex(0x8FA3B5));

    lv_scr_load(screen);
    initialized = 1;
}

static void openrig_ui_refresh_blocks(const OpenRigSnapshot* snapshot)
{
    for (uint8_t block = 0; block < OPENRIG_BLOCK_COUNT; block++)
    {
        const OpenRigBlock* value = &snapshot->protocol.block[block];
        const OpenRigCatalogModel* model = openrig_catalog_find_model(value->category, value->model);
        char buffer[160];

        if (blocks_initialized && (memcmp(&displayed_block[block], value, sizeof(*value)) == 0))
            continue;
        displayed_block[block] = *value;

        lv_obj_set_style_bg_color(block_card[block].card,
                                  (value->flags & 1U) ? lv_color_hex(0x284432) :
                                  lv_color_hex(0x252B31), LV_PART_MAIN);
        lv_obj_set_style_border_color(block_card[block].card,
                                      (value->flags & 1U) ? lv_color_hex(0x58A56F) :
                                      lv_color_hex(0x596A78), LV_PART_MAIN);
        openrig_ui_set_text_if_changed(block_card[block].state_label,
                                       (value->flags & 1U) ? "ON" : "OFF");
        openrig_ui_set_text_if_changed(lv_obj_get_child(block_card[block].enable_button, 0),
                                       (value->flags & 1U) ? "ON" : "OFF");
        lv_obj_set_style_bg_color(block_card[block].enable_button,
                                  (value->flags & 1U) ? lv_color_hex(0x31875B) :
                                  lv_color_hex(0x7A3E3E), LV_PART_MAIN);

        if ((value->id != block) && (snapshot->protocol.hello_received == 0))
            continue;

        if (model != NULL)
        {
            snprintf(buffer, sizeof(buffer), "%s\n%s", openrig_catalog_category_name(value->category),
                     model->name);
        }
        else
        {
            snprintf(buffer, sizeof(buffer), "Cat %u\nModel %u", value->category, value->model);
        }
        openrig_ui_set_text_if_changed(block_card[block].model_label, buffer);
        snprintf(buffer, sizeof(buffer), "%u  %u  %u  %u",
                 value->parameter[0], value->parameter[1],
                 value->parameter[2], value->parameter[3]);
        openrig_ui_set_text_if_changed(block_card[block].values_label, buffer);
    }
    blocks_initialized = 1;
}

static void openrig_ui_refresh_editors(const OpenRigSnapshot* snapshot)
{
    const OpenRigBlock* block = &snapshot->protocol.block[editor_block];
    const OpenRigCatalogModel* model = openrig_catalog_find_model(block->category, block->model);

    if (lv_obj_has_flag(block_editor, LV_OBJ_FLAG_HIDDEN) &&
        lv_obj_has_flag(global_editor, LV_OBJ_FLAG_HIDDEN))
        return;

    updating_sliders = 1;
    lv_label_set_text_fmt(block_editor_title, "%s - %s", openrig_catalog_block_slot(editor_block),
                          model != NULL ? model->name : "Unknown model");

    for (uint8_t parameter = 0; parameter < OPENRIG_BLOCK_PARAMETER_COUNT; parameter++)
    {
        const char* label = (model != NULL) ? model->parameter[parameter] :
                            "Param";
        lv_label_set_text_fmt(block_editor_label[parameter], "%s: %u", label,
                              block->parameter[parameter]);
        lv_slider_set_value(block_editor_slider[parameter], block->parameter[parameter],
                            LV_ANIM_OFF);
    }

    if (!lv_obj_has_flag(global_editor, LV_OBJ_FLAG_HIDDEN))
    {
        char options[1400] = {0};
        size_t offset = 0;

        for (uint8_t parameter = OPENRIG_FIRST_PARAMETER_ID;
             parameter <= OPENRIG_LAST_PARAMETER_ID; parameter++)
        {
            char value_text[8];
            int written;

            if (snapshot->protocol.parameter_valid[parameter])
                snprintf(value_text, sizeof(value_text), "%u",
                         snapshot->protocol.parameters[parameter]);
            else
                strcpy(value_text, "--");

            written = snprintf(&options[offset], sizeof(options) - offset, "%s%s: %s",
                               offset > 0 ? "\n" : "", parameter_name[parameter], value_text);
            if (written < 0 || (size_t)written >= (sizeof(options) - offset))
                break;
            offset += (size_t)written;
        }

        if (strcmp(global_options_text, options) != 0)
        {
            strncpy(global_options_text, options, sizeof(global_options_text) - 1);
            global_options_text[sizeof(global_options_text) - 1] = 0;
            lv_dropdown_set_options(global_dropdown, global_options_text);
            lv_dropdown_set_selected(global_dropdown,
                                     selected_global_parameter - OPENRIG_FIRST_PARAMETER_ID);
        }

        {
            char value_text[8];
            if (snapshot->protocol.parameter_valid[selected_global_parameter])
                snprintf(value_text, sizeof(value_text), "%u",
                         snapshot->protocol.parameters[selected_global_parameter]);
            else
                strcpy(value_text, "--");
            openrig_ui_set_text_if_changed(global_value_label, value_text);
        }
        openrig_ui_set_text_if_changed(global_selected_label,
                                       parameter_name[selected_global_parameter]);
        lv_slider_set_value(global_slider,
                            snapshot->protocol.parameters[selected_global_parameter],
                            LV_ANIM_OFF);
    }
    updating_sliders = 0;
}

static const char* openrig_ui_hello_text(const OpenRigSnapshot* snapshot)
{
    switch (snapshot->hello_status)
    {
        case OPENRIG_HELLO_OK: return "HELLO OK";
        case OPENRIG_HELLO_WAITING: return "HELLO waiting";
        case OPENRIG_HELLO_TIMEOUT: return "No HELLO reply: update pedal OpenRig firmware";
        case OPENRIG_HELLO_INCOMPATIBLE: return "Protocol major mismatch";
        default: return "USB not enumerated";
    }
}

static const char* openrig_ui_reset_reason(int reason)
{
    static const char* const names[] =
    {
        "unknown", "power-on", "external", "software", "panic", "interrupt watchdog",
        "task watchdog", "other watchdog", "deep sleep", "brownout", "SDIO"
    };
    return ((reason >= 0) && ((size_t)reason < (sizeof(names) / sizeof(names[0])))) ?
           names[reason] : "unknown";
}

static const char* openrig_ui_select_source(uint8_t source)
{
    switch (source)
    {
        case OPENRIG_SELECT_SOURCE_TOUCH: return "touch";
        case OPENRIG_SELECT_SOURCE_FOOTSWITCH: return "footswitch";
        case OPENRIG_SELECT_SOURCE_MIDI_CONTROL: return "MIDI/control";
        default: return "none";
    }
}

static void openrig_ui_refresh_diagnostics(const OpenRigSnapshot* snapshot)
{
    char text[1450];

    if (lv_obj_has_flag(diagnostic_panel, LV_OBJ_FLAG_HIDDEN))
        return;

    snprintf(text, sizeof(text),
        "USB: %s   VID/PID: %s\n"
        "HELLO: %s (role %u, proto %u.%u)\n"
        "Firmware: %u.%u.%u   installed: %s   features: 0x%04X   slots/blocks: %u/%u\n"
        "Activity: subscribes %lu   preset selects %lu   last %s slot %u\n"
        "Protocol error: cmd 0x%02X code %u   parse/reassembly/transport: %u/%u/%u\n"
        "TX %lu: %.160s\n"
        "RX %lu: %.160s\n"
        "Heap: %lu bytes   PSRAM: %lu bytes   Reset: %s\n"
        "Power: Polar 9V only; Polar USB-C host supplies ToneX VBUS. GPIO43/44 remain MIDI UART; no serial console dependency.",
        snapshot->connected ? "connected" : "disconnected",
        snapshot->connected ? "1209:A201" : "----:----",
        openrig_ui_hello_text(snapshot), snapshot->protocol.role,
        snapshot->protocol.protocol_major, snapshot->protocol.protocol_minor,
        snapshot->protocol.firmware_major, snapshot->protocol.firmware_minor,
        snapshot->protocol.firmware_patch, snapshot->protocol.installed ? "flash" : "RAM/test",
        snapshot->protocol.features, snapshot->protocol.slots, snapshot->protocol.block_count,
        (unsigned long)snapshot->subscribe_count, (unsigned long)snapshot->select_count,
        openrig_ui_select_source(snapshot->last_select_source), snapshot->last_select_slot + 1,
        snapshot->protocol.error_command, snapshot->protocol.error_code,
        (unsigned int)snapshot->parse_error_count,
        (unsigned int)snapshot->reassembly_overflow_count,
        (unsigned int)snapshot->transport_error_count,
        (unsigned long)snapshot->sent_count,
        snapshot->last_sent_sysex, (unsigned long)snapshot->received_count,
        snapshot->last_received_sysex, (unsigned long)snapshot->free_heap,
        (unsigned long)snapshot->free_psram, openrig_ui_reset_reason(snapshot->reset_reason));
    lv_label_set_text(diagnostic_label, text);
}

static void openrig_ui_refresh_tuner(const OpenRigSnapshot* snapshot)
{
    static const char* note_name[] =
    {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    char note_text[16];
    char cents_text[32];

    if (!snapshot->protocol.tuner_active)
    {
        lv_obj_add_flag(tuner_panel, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    if (lv_obj_has_flag(tuner_panel, LV_OBJ_FLAG_HIDDEN))
    {
        lv_obj_clear_flag(tuner_panel, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(tuner_panel);
    }
    snprintf(note_text, sizeof(note_text), "%s%d",
             note_name[snapshot->protocol.tuner_note % 12],
             (snapshot->protocol.tuner_note / 12) - 1);
    snprintf(cents_text, sizeof(cents_text), "%+d cents", snapshot->protocol.tuner_cents);
    openrig_ui_set_text_if_changed(tuner_note_large, note_text);
    openrig_ui_set_text_if_changed(tuner_cents_label, cents_text);
    openrig_ui_set_text_if_changed(tuner_status_label,
                                   snapshot->protocol.tuner_locked ? "Locked" : "Play a string");
}

void openrig_ui_refresh(void)
{
    uint32_t now = openrig_ui_now_ms();
    OpenRigSnapshot snapshot;
    const OpenRigPreset* preset;
    if (!initialized || ((last_refresh_ms != 0) && ((now - last_refresh_ms) < OPENRIG_UI_REFRESH_MS)))
        return;
    last_refresh_ms = now;

    openrig_usb_get_snapshot(&snapshot);
    preset = &snapshot.protocol.preset[snapshot.protocol.active_slot];

    if ((last_active_slot != snapshot.protocol.active_slot) ||
        (strcmp(last_preset_name, preset->name) != 0))
    {
        char title[80];
        snprintf(title, sizeof(title), "%02u  %s", snapshot.protocol.active_slot + 1,
                 preset->name[0] != 0 ? preset->name : "Empty / not synced");
        openrig_ui_set_text_if_changed(preset_label, title);
        snprintf(title, sizeof(title), "Bank %u / Preset %u",
                 (snapshot.protocol.active_slot / 4) + 1, snapshot.protocol.active_slot + 1);
        openrig_ui_set_text_if_changed(bank_label, title);
        last_active_slot = snapshot.protocol.active_slot;
        strncpy(last_preset_name, preset->name, sizeof(last_preset_name) - 1);
        last_preset_name[sizeof(last_preset_name) - 1] = 0;
    }

    openrig_ui_set_text_if_changed(connection_label,
        snapshot.connected ? "USB OpenRig 1209:A201 - 9V to Polar only; Polar USB-C supplies ToneX VBUS."
                           : "POWER: 9V only to Polar. USB-C Polar -> ToneX supplies VBUS. Leave ToneX disconnected.");
    {
        char tuner_text[64];
        const char* note_name[] =
        {
            "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
        };
        snprintf(tuner_text, sizeof(tuner_text), "Tuner: %s  %s%d %d ct%s",
                 snapshot.protocol.tuner_active ? "on" : "off",
                 note_name[snapshot.protocol.tuner_note % 12],
                 (snapshot.protocol.tuner_note / 12) - 1,
                 snapshot.protocol.tuner_cents,
                 snapshot.protocol.tuner_locked ? " locked" : "");
        openrig_ui_set_text_if_changed(tuner_label, tuner_text);
    }

    openrig_ui_refresh_blocks(&snapshot);
    openrig_ui_refresh_editors(&snapshot);
    openrig_ui_refresh_tuner(&snapshot);
    if (!lv_obj_has_flag(diagnostic_panel, LV_OBJ_FLAG_HIDDEN))
        openrig_ui_refresh_diagnostics(&snapshot);
}

#else

void openrig_ui_init(void)
{
}

void openrig_ui_refresh(void)
{
}

#endif
