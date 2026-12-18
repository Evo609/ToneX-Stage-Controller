/*
 Phone panel for a ToneX One running OpenRig, served by the Builty web server.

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
#include "openrig_web.h"
#include "midi_helper.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"

#include "openrig_buttons.h"
#include "openrig_catalog.h"
#include "openrig_diag.h"
#include "openrig_lang.h"
#include "openrig_skins.h"
#include "openrig_usb.h"
#include "control.h"

#define STATE_SIZE      12288
#define COMMAND_SIZE    48

typedef struct
{
    char* text;
    size_t size;
    size_t used;
} Json;

static void json_add(Json* json, const char* format, ...)
{
    va_list args;
    int length;

    if (json->used >= json->size)
        return;
    va_start(args, format);
    length = vsnprintf(json->text + json->used, json->size - json->used, format, args);
    va_end(args);
    json->used = ((length < 0) || ((size_t)length >= (json->size - json->used))) ? json->size :
                 (json->used + (size_t)length);
}

// Names come from the pedal: only printable ASCII, with quotes and backslashes escaped
static void json_add_string(Json* json, const char* text)
{
    json_add(json, "\"");
    for (; *text != 0; text++)
    {
        if ((*text == '"') || (*text == '\\'))
            json_add(json, "\\%c", *text);
        else if ((*text >= 0x20) && (*text < 0x7F))
            json_add(json, "%c", *text);
    }
    json_add(json, "\"");
}

static void build_state(Json* json, const OpenRigStatus* status)
{
    uint8_t ready = status->connected && (status->hello_status == OPENRIG_HELLO_OK);

    json_add(json, "{\"ready\":%u,\"connected\":%u,\"fw\":\"%u.%u.%u\",\"slot\":%u,\"tuner\":%u,\"presets\":[",
             ready, status->connected, status->firmware_major, status->firmware_minor, status->firmware_patch,
             status->active_slot, status->tuner_on);
    for (uint8_t slot = 0; (slot < OPENRIG_PRESET_COUNT) && status->presets_known; slot++)
    {
        json_add(json, "%s{\"on\":%u,\"name\":", slot ? "," : "", status->preset[slot].flags & 1U);
        json_add_string(json, status->preset[slot].name);
        json_add(json, "}");
    }

    json_add(json, "],\"params\":{");
    for (uint8_t id = OPENRIG_FIRST_PARAMETER_ID, first = 1; (id <= OPENRIG_LAST_PARAMETER_ID) && status->parameters_known; id++)
    {
        if (status->parameter_valid[id])
        {
            json_add(json, "%s\"%u\":%u", first ? "" : ",", id, status->parameters[id]);
            first = 0;
        }
    }

    json_add(json, "},\"blocks\":[");
    for (uint8_t index = 0; (index < OPENRIG_BLOCK_COUNT) && status->blocks_known; index++)
    {
        const OpenRigBlock* block = &status->block[status->chain_order[index]];
        const OpenRigCatalogModel* model = openrig_catalog_find_model(block->category, block->model);

        json_add(json, "%s{\"id\":%u,\"on\":%u,\"category\":", index ? "," : "",
                 status->chain_order[index], block->flags & 1U);
        json_add_string(json, openrig_catalog_category_name(block->category));
        json_add(json, ",\"model\":");
        json_add_string(json, (model != NULL) ? model->name : "?");
        json_add(json, ",\"knobs\":[");
        for (uint8_t knob = 0, first = 1; knob < OPENRIG_BLOCK_PARAMETER_COUNT; knob++)
        {
            char number[12];

            if ((model != NULL) && !(model->parameter_used_mask & (1U << knob)))
                continue;
            snprintf(number, sizeof(number), "Param %u", (unsigned)(knob + 1) & 7U);
            json_add(json, "%s{\"i\":%u,\"v\":%u,\"name\":", first ? "" : ",", knob, block->parameter[knob]);
            json_add_string(json, (model != NULL) ? model->parameter[knob] : number);
            json_add(json, "}");
            first = 0;
        }
        json_add(json, "]}");
    }
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    // the page shows the settings of the IK firmware
    json_add(json, "],\"ik\":1");
    {
        uint8_t status;
        uint8_t data1;
        uint8_t data2;
        uint8_t listen;
        uint32_t count;

        // the last MIDI message, so that what a controller really sends can be seen
        midi_helper_last_message(&status, &data1, &data2, &listen, &count);
        json_add(json, ",\"midi\":[%u,%u,%u,%u,%lu]", status, data1, data2, listen, (unsigned long)count);
    }
#if !CONFIG_TONEX_CONTROLLER_DISPLAY_SMALL
    // the amp picture of every preset, chosen on the screen or here
    json_add(json, ",\"skins\":[");
    for (uint8_t slot = 0; slot < OPENRIG_PRESET_COUNT; slot++)
        json_add(json, "%s%u", slot ? "," : "", openrig_settings_skin(slot));
    json_add(json, "]");
#endif
#if CONFIG_TONEX_CONTROLLER_DISPLAY_SMALL
    // no touch: the switches of the board follow the settings of the main page
    json_add(json, ",\"small\":1");
#endif
    {
        uint16_t fails;
        uint8_t reason;
        uint8_t index;

        // pictures and memory, for the diagnostics: pictures in the partition, failed loads, the last reason,
        // the index, free internal memory and its lowest, free picture memory and its lowest, all in KB
        openrig_skin_failures(&fails, &reason, &index);
        json_add(json, ",\"mem\":[%u,%u,%u,%u,%u,%u,%u,%u]", openrig_skins_count(), (unsigned)fails, reason, index,
                 (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
                 (unsigned)(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) / 1024),
                 (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024),
                 (unsigned)(heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM) / 1024));
    }
    json_add(json, ",\"lang\":%u,\"langs\":[", openrig_settings_language());
#else
    json_add(json, "],\"lang\":%u,\"langs\":[", openrig_settings_language());
#endif
    for (uint8_t language = 0; language < OPENRIG_LANG_COUNT; language++)
        json_add(json, "%s\"%s\"", language ? "," : "", openrig_lang_name(language));
    json_add(json, "],\"version\":");
    json_add_string(json, esp_app_get_description()->version);
    json_add(json, ",\"hold\":%u,\"swap\":%u,\"last\":", openrig_settings_hold_seconds(),
             openrig_settings_swap_footswitches());
    {
        uint8_t count;
        uint8_t last = openrig_button_last(&count);

        json_add(json, "[%u,%u],\"buttons\":[", last, count);
    }
    for (uint8_t button = 0; button < OPENRIG_BUTTON_COUNT; button++)
        json_add(json, "%s%u", button ? "," : "", openrig_button_action(button));
    {
        OpenRigInputs inputs;

        // the external board: found, used, left, right, pressed last (255: none yet)
        openrig_inputs_get(&inputs);
        json_add(json, "],\"ext\":[%u,%u,%u,%u,%u", inputs.found, inputs.used, openrig_settings_input(0),
                 openrig_settings_input(1), inputs.last);
    }
    // what the program numbers do by default
    json_add(json, "],\"map\":[");
    for (uint8_t program = 0; program < (OPENRIG_BUTTON_COUNT - OPENRIG_BUTTON_PROGRAM); program++)
        json_add(json, "%s%u", program ? "," : "", control_get_pc_map()[program]);
    {
        OpenRigDiag diag;

        openrig_diag_get(&diag);
        json_add(json, "],\"diag\":[%u,%u,%u,%u,%lu,%lu", diag.start, diag.watched, diag.restored, diag.low_voltage,
                 (unsigned long)diag.errors, (unsigned long)(esp_timer_get_time() / 60000000));
    }
    json_add(json, "]}");
}

static esp_err_t state_handler(httpd_req_t* req)
{
    OpenRigStatus* status = heap_caps_malloc(sizeof(OpenRigStatus), MALLOC_CAP_SPIRAM);
    Json json = { heap_caps_malloc(STATE_SIZE, MALLOC_CAP_SPIRAM), STATE_SIZE, 0 };
    esp_err_t result = ESP_FAIL;

    if ((status != NULL) && (json.text != NULL))
    {
        // all zero before the first pedal connects
        openrig_usb_get_status(status);
        build_state(&json, status);
        if (json.used < json.size)
        {
            httpd_resp_set_type(req, "application/json");
            httpd_resp_set_hdr(req, "Cache-Control", "no-store");
            result = httpd_resp_send(req, json.text, (ssize_t)json.used);
        }
    }
    free(status);
    free(json.text);
    if (result != ESP_OK)
        httpd_resp_send_500(req);
    return result;
}

// "<letter> <number> [number] [number]". Values are range checked by the session.
static uint8_t run_command(const char* text)
{
    unsigned a = 0;
    unsigned b = 0;
    unsigned c = 0;
    char command = 0;
    int count = sscanf(text, "%c %u %u %u", &command, &a, &b, &c);

    // the only command with values above 127
    if ((command == 'a') && (count == 3) && (a < OPENRIG_BUTTON_COUNT) && (b <= 255))
        return openrig_button_set((uint8_t)a, (uint8_t)b);

    if ((a > 127) || (b > 127) || (c > 127))
        return 0;

    if ((command == 's') && (count == 2))
        openrig_usb_select_preset((uint8_t)a);
    else if ((command == 'p') && (count == 3))
        openrig_usb_set_parameter((uint8_t)a, (uint8_t)b);
    else if ((command == 'b') && (count == 3))
        openrig_usb_set_block_enabled((uint8_t)a, (uint8_t)b);
    else if ((command == 'k') && (count == 4))
        openrig_usb_set_block_parameter((uint8_t)a, (uint8_t)b, (uint8_t)c);
    else if ((command == 't') && (count == 2))
        openrig_usb_set_tuner((uint8_t)a);
    else if ((command == 'h') && (count == 2))
        openrig_settings_set_hold_seconds((uint8_t)a);
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    // the amp picture of a preset: 0 to 27, 255 for none
    else if ((command == 'g') && (count == 3) && (a < OPENRIG_PRESET_COUNT) && ((b < 28) || (b == 255)))
        openrig_settings_set_skin((uint8_t)a, (uint8_t)b);
#endif
    else if ((command == 'l') && (count == 2) && (a < OPENRIG_LANG_COUNT))
        openrig_settings_set_language((uint8_t)a);
    else if ((command == 'w') && (count == 2))
        openrig_settings_set_swap_footswitches((uint8_t)a);
    else if ((command == 'i') && (count == 3) && (a < 2) && (b < 16))
        openrig_settings_set_input((uint8_t)a, (uint8_t)b);
    else if ((command == 'd') && (count == 2))
        openrig_settings_reset_buttons();
    else if ((command == 'c') && (count == 2))
        openrig_diag_clear();
    else
        return 0;
    return 1;
}

static esp_err_t command_handler(httpd_req_t* req)
{
    char text[COMMAND_SIZE];
    int length = 0;

    // Only the panel sends this header; a page from another site cannot
    if ((httpd_req_get_hdr_value_len(req, "X-Panel") == 0) && (httpd_req_get_hdr_value_len(req, "X-OpenRig") == 0))
        return httpd_resp_send_err(req, HTTPD_403_FORBIDDEN, "Use the panel");

    if ((req->content_len > 0) && (req->content_len < sizeof(text)))
        length = httpd_req_recv(req, text, req->content_len);
    if (length <= 0)
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Bad command");
    text[length] = 0;

    if (!run_command(text))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Bad command");
    return httpd_resp_send(req, "ok", 2);
}

static esp_err_t page_handler(httpd_req_t* req)
{
    extern const unsigned char page_start[] asm("_binary_openrig_html_start");
    extern const unsigned char page_end[]   asm("_binary_openrig_html_end");

    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
    return httpd_resp_send(req, (const char*)page_start, page_end - page_start);
}

void openrig_web_register(httpd_handle_t server)
{
    static const httpd_uri_t handlers[OPENRIG_WEB_HANDLERS] =
    {
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
        // the page finds its own address, so the same page serves both editions
        { .uri = "/stage", .method = HTTP_GET, .handler = page_handler },
        { .uri = "/stage/state", .method = HTTP_GET, .handler = state_handler },
        { .uri = "/stage/set", .method = HTTP_POST, .handler = command_handler },
#else
        { .uri = "/openrig", .method = HTTP_GET, .handler = page_handler },
        { .uri = "/openrig/state", .method = HTTP_GET, .handler = state_handler },
        { .uri = "/openrig/set", .method = HTTP_POST, .handler = command_handler },
#endif
    };

    for (size_t index = 0; index < OPENRIG_WEB_HANDLERS; index++)
        httpd_register_uri_handler(server, &handlers[index]);
}
