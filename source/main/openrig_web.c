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
#include <sys/param.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#endif

#include "openrig_buttons.h"
#include "openrig_catalog.h"
#include "openrig_diag.h"
#include "openrig_lang.h"
#include "openrig_skins.h"
#include "openrig_usb.h"
#include "control.h"
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
#include "tonex_link.h"
#include "wifi_config.h"
#endif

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
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    // the parameters of the editor of the app, ids from TONEX_EDITOR_FIRST: see /stage/catalog
    if (ready && status->parameters_known)
    {
        uint16_t count = tonex_link_raw_count();
        TonexLinkRaw* raw = heap_caps_malloc(sizeof(TonexLinkRaw) * count, MALLOC_CAP_SPIRAM);

        count = (raw != NULL) ? tonex_link_read_raw(raw, count) : 0;
        for (uint8_t id = TONEX_EDITOR_FIRST; (id < TONEX_EDITOR_FIRST + tonex_editor_count()) && (count > 0); id++)
        {
            int source = tonex_editor_source(id);

            if ((source >= 0) && (source < count))
                json_add(json, ",\"%u\":%u", id, raw[source].value);
        }
        free(raw);
    }
#endif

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
    // "n 0": the Wi-Fi of the controller off, as by its switch (after the answer has gone); "n 1" on
    else if ((command == 'n') && (count == 2) && (a <= 1))
        wifi_config_set_enabled((uint8_t)a);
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

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
// What the app may back up and restore: the settings of TonexOneController and of this edition
static const char* const backup_namespaces[] = { "storage", "tonexstage" };
#define BACKUP_HEADER       "TONEXSTAGE-BACKUP 1 "
#define BACKUP_MAX          (64 * 1024)
#define OTA_CHUNK           4096

static uint8_t from_panel(httpd_req_t* req)
{
    // Only the panel and the app send this header; a page from another site cannot
    return (httpd_req_get_hdr_value_len(req, "X-Panel") > 0) || (httpd_req_get_hdr_value_len(req, "X-OpenRig") > 0);
}

static void restart_task(void* arg)
{
    (void)arg;
    vTaskDelay(pdMS_TO_TICKS(1500));
    esp_restart();
}

static void restart_soon(void)
{
    xTaskCreate(restart_task, "restart", 2048, NULL, 5, NULL);
}

static const char* nvs_type_name(nvs_type_t type)
{
    switch (type)
    {
        case NVS_TYPE_U8: return "u8";
        case NVS_TYPE_I8: return "i8";
        case NVS_TYPE_U16: return "u16";
        case NVS_TYPE_I16: return "i16";
        case NVS_TYPE_U32: return "u32";
        case NVS_TYPE_I32: return "i32";
        case NVS_TYPE_U64: return "u64";
        case NVS_TYPE_I64: return "i64";
        case NVS_TYPE_STR: return "str";
        case NVS_TYPE_BLOB: return "blob";
        default: return NULL;
    }
}

// One entry as a line: namespace, key, type and the value as hex
static size_t backup_line(nvs_handle_t handle, const char* space, const nvs_entry_info_t* info, char* line, size_t size,
                          uint8_t* data, size_t data_size)
{
    const char* type = nvs_type_name(info->type);
    size_t length = 0;
    size_t used;
    uint64_t number = 0;
    esp_err_t err = ESP_FAIL;

    if (type == NULL)
        return 0;
    switch (info->type)
    {
        case NVS_TYPE_U8: err = nvs_get_u8(handle, info->key, (uint8_t*)&number); length = 1; break;
        case NVS_TYPE_I8: err = nvs_get_i8(handle, info->key, (int8_t*)&number); length = 1; break;
        case NVS_TYPE_U16: err = nvs_get_u16(handle, info->key, (uint16_t*)&number); length = 2; break;
        case NVS_TYPE_I16: err = nvs_get_i16(handle, info->key, (int16_t*)&number); length = 2; break;
        case NVS_TYPE_U32: err = nvs_get_u32(handle, info->key, (uint32_t*)&number); length = 4; break;
        case NVS_TYPE_I32: err = nvs_get_i32(handle, info->key, (int32_t*)&number); length = 4; break;
        case NVS_TYPE_U64: err = nvs_get_u64(handle, info->key, &number); length = 8; break;
        case NVS_TYPE_I64: err = nvs_get_i64(handle, info->key, (int64_t*)&number); length = 8; break;
        case NVS_TYPE_STR:
            length = data_size;
            err = nvs_get_str(handle, info->key, (char*)data, &length);
            if ((err == ESP_OK) && (length > 0))
                length--;
            break;
        case NVS_TYPE_BLOB:
            length = data_size;
            err = nvs_get_blob(handle, info->key, data, &length);
            break;
        default:
            break;
    }
    if (err != ESP_OK)
        return 0;
    if ((info->type != NVS_TYPE_STR) && (info->type != NVS_TYPE_BLOB))
        memcpy(data, &number, length);
    used = (size_t)snprintf(line, size, "%s\t%s\t%s\t", space, info->key, type);
    if (used + (length * 2) + 2 > size)
        return 0;
    for (size_t index = 0; index < length; index++)
        used += (size_t)snprintf(line + used, size - used, "%02x", data[index]);
    line[used++] = '\n';
    line[used] = 0;
    return used;
}

static esp_err_t backup_handler(httpd_req_t* req)
{
    const esp_app_desc_t* app = esp_app_get_description();
    char* line;
    uint8_t* data;
    char header[96];

    if (!from_panel(req))
        return httpd_resp_send_err(req, HTTPD_403_FORBIDDEN, "Use the app");
    line = heap_caps_malloc(BACKUP_MAX / 4, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    data = heap_caps_malloc(BACKUP_MAX / 8, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if ((line == NULL) || (data == NULL))
    {
        heap_caps_free(line);
        heap_caps_free(data);
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "No memory");
    }
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    httpd_resp_set_hdr(req, "Content-Disposition", "attachment; filename=\"tonex-stage.backup\"");
    snprintf(header, sizeof(header), BACKUP_HEADER "%s\n", app->version);
    httpd_resp_send_chunk(req, header, HTTPD_RESP_USE_STRLEN);
    for (size_t space = 0; space < (sizeof(backup_namespaces) / sizeof(backup_namespaces[0])); space++)
    {
        nvs_iterator_t it = NULL;
        nvs_handle_t handle;

        if (nvs_open(backup_namespaces[space], NVS_READONLY, &handle) != ESP_OK)
            continue;
        esp_err_t err = nvs_entry_find(NVS_DEFAULT_PART_NAME, backup_namespaces[space], NVS_TYPE_ANY, &it);
        while ((err == ESP_OK) && (it != NULL))
        {
            nvs_entry_info_t info;
            size_t length;

            nvs_entry_info(it, &info);
            length = backup_line(handle, backup_namespaces[space], &info, line, BACKUP_MAX / 4, data, BACKUP_MAX / 8);
            if (length > 0)
                httpd_resp_send_chunk(req, line, length);
            err = nvs_entry_next(&it);
        }
        nvs_release_iterator(it);
        nvs_close(handle);
    }
    heap_caps_free(line);
    heap_caps_free(data);
    return httpd_resp_send_chunk(req, NULL, 0);
}

static uint8_t hex_value(char c)
{
    if ((c >= '0') && (c <= '9'))
        return (uint8_t)(c - '0');
    if ((c >= 'a') && (c <= 'f'))
        return (uint8_t)(c - 'a' + 10);
    if ((c >= 'A') && (c <= 'F'))
        return (uint8_t)(c - 'A' + 10);
    return 0xFF;
}

// One line back into the settings; 0 when it is not one of ours
static uint8_t restore_line(char* line, uint8_t* data, size_t data_size)
{
    char* fields[4];
    size_t length;
    nvs_handle_t handle;
    esp_err_t err = ESP_FAIL;
    uint64_t number = 0;
    uint8_t allowed = 0;

    for (uint8_t index = 0; index < 4; index++)
    {
        fields[index] = line;
        line = (index < 3) ? strchr(line, '\t') : NULL;
        if ((index < 3) && (line == NULL))
            return 0;
        if (line != NULL)
            *line++ = 0;
    }
    for (size_t space = 0; space < (sizeof(backup_namespaces) / sizeof(backup_namespaces[0])); space++)
        allowed |= strcmp(fields[0], backup_namespaces[space]) == 0;
    length = strlen(fields[3]) / 2;
    if (!allowed || (strlen(fields[1]) >= NVS_KEY_NAME_MAX_SIZE) || (length + 1 > data_size))
        return 0;
    for (size_t index = 0; index < length; index++)
    {
        uint8_t high = hex_value(fields[3][index * 2]);
        uint8_t low = hex_value(fields[3][(index * 2) + 1]);

        if ((high > 15) || (low > 15))
            return 0;
        data[index] = (uint8_t)((high << 4) | low);
    }
    data[length] = 0;
    if (length <= 8)
        memcpy(&number, data, length);
    if (nvs_open(fields[0], NVS_READWRITE, &handle) != ESP_OK)
        return 0;
    if (strcmp(fields[2], "u8") == 0) err = nvs_set_u8(handle, fields[1], (uint8_t)number);
    else if (strcmp(fields[2], "i8") == 0) err = nvs_set_i8(handle, fields[1], (int8_t)number);
    else if (strcmp(fields[2], "u16") == 0) err = nvs_set_u16(handle, fields[1], (uint16_t)number);
    else if (strcmp(fields[2], "i16") == 0) err = nvs_set_i16(handle, fields[1], (int16_t)number);
    else if (strcmp(fields[2], "u32") == 0) err = nvs_set_u32(handle, fields[1], (uint32_t)number);
    else if (strcmp(fields[2], "i32") == 0) err = nvs_set_i32(handle, fields[1], (int32_t)number);
    else if (strcmp(fields[2], "u64") == 0) err = nvs_set_u64(handle, fields[1], number);
    else if (strcmp(fields[2], "i64") == 0) err = nvs_set_i64(handle, fields[1], (int64_t)number);
    else if (strcmp(fields[2], "str") == 0) err = nvs_set_str(handle, fields[1], (const char*)data);
    else if (strcmp(fields[2], "blob") == 0) err = nvs_set_blob(handle, fields[1], data, length);
    if (err == ESP_OK)
        err = nvs_commit(handle);
    nvs_close(handle);
    return err == ESP_OK;
}

static esp_err_t restore_handler(httpd_req_t* req)
{
    char* text;
    uint8_t* data;
    size_t received = 0;
    unsigned restored = 0;
    char reply[48];

    if (!from_panel(req))
        return httpd_resp_send_err(req, HTTPD_403_FORBIDDEN, "Use the app");
    if ((req->content_len == 0) || (req->content_len >= BACKUP_MAX))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Bad backup");
    text = heap_caps_malloc(BACKUP_MAX, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    data = heap_caps_malloc(BACKUP_MAX / 8, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if ((text == NULL) || (data == NULL))
    {
        heap_caps_free(text);
        heap_caps_free(data);
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "No memory");
    }
    while (received < req->content_len)
    {
        int part = httpd_req_recv(req, text + received, req->content_len - received);

        if (part == HTTPD_SOCK_ERR_TIMEOUT)
            continue;
        if (part <= 0)
            break;
        received += (size_t)part;
    }
    text[received] = 0;
    if ((received != req->content_len) || (strncmp(text, BACKUP_HEADER, strlen(BACKUP_HEADER)) != 0))
    {
        heap_caps_free(text);
        heap_caps_free(data);
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Bad backup");
    }
    for (char* line = strchr(text, '\n'); line != NULL; )
    {
        char* next;

        line++;
        next = strchr(line, '\n');
        if (next != NULL)
            *next = 0;
        if (*line != 0)
            restored += restore_line(line, data, BACKUP_MAX / 8);
        line = next;
    }
    heap_caps_free(text);
    heap_caps_free(data);
    snprintf(reply, sizeof(reply), "ok %u", restored);
    httpd_resp_send(req, reply, HTTPD_RESP_USE_STRLEN);
    // the settings are read at start
    restart_soon();
    return ESP_OK;
}

// The editor of the app, in the format of its CATALOG.md (version 1): for each kind of block, its models and their
// parameters, with the ids of /stage/state and of "p id value"
static void catalog_param(Json* json, const TonexEditorParam* param, const TonexLinkRaw* raw, uint16_t count)
{
    const TonexLinkRaw* info = (param->source < count) ? &raw[param->source] : NULL;
    uint8_t type = (info != NULL) ? info->type : TONEX_LINK_RAW_TYPE_RANGE;
    // the ids of the Stage take 0 to 127 also for a switch; those of the editor its number
    uint8_t whole = (param->id >= TONEX_EDITOR_FIRST) && (type != TONEX_LINK_RAW_TYPE_RANGE);
    long min = whole ? lroundf(info->min) : 0;
    long max = whole ? lroundf(info->max) : 127;

    json_add(json, "{\"id\":%u,\"name\":", param->id);
    json_add_string(json, param->name);
    json_add(json, ",\"min\":%ld,\"max\":%ld", min, max);
    if (param->unit[0] != 0)
    {
        json_add(json, ",\"unit\":");
        json_add_string(json, param->unit);
    }
    if (param->options != NULL)
    {
        const char* option = param->options;

        json_add(json, ",\"options\":[\"");
        for (; *option != 0; option++)
        {
            if (*option == '|')
                json_add(json, "\",\"");
            else
                json_add(json, "%c", *option);
        }
        json_add(json, "\"]");
    }
    else if (!whole && (info != NULL))
    {
        // what the pedal shows at 0 and at 127
        json_add(json, ",\"lo\":%g,\"hi\":%g,\"decimals\":%u", (double)info->min, (double)info->max, param->decimals);
    }
    json_add(json, "}");
}

static esp_err_t catalog_handler(httpd_req_t* req)
{
    uint8_t categories;
    const TonexEditorCategory* category = tonex_editor_categories(&categories);
    uint16_t count = tonex_link_raw_count();
    TonexLinkRaw* raw = heap_caps_malloc(sizeof(TonexLinkRaw) * count, MALLOC_CAP_SPIRAM);
    Json json = { heap_caps_malloc(STATE_SIZE * 2, MALLOC_CAP_SPIRAM), STATE_SIZE * 2, 0 };
    esp_err_t result = ESP_FAIL;

    if ((raw != NULL) && (json.text != NULL))
    {
        count = tonex_link_read_raw(raw, count);
        json_add(&json, "{\"version\":1,\"categories\":[");
        for (uint8_t c = 0; c < categories; c++, category++)
        {
            json_add(&json, "%s{\"category\":", c ? "," : "");
            json_add_string(&json, openrig_catalog_category_name(category->category));
            if (category->model_id)
                json_add(&json, ",\"model\":%u,\"models\":[", category->model_id);
            else
                json_add(&json, ",\"model\":-1,\"models\":[");
            for (uint8_t m = 0; m < category->model_count; m++)
            {
                const TonexEditorModel* model = &category->models[m];

                json_add(&json, "%s{\"value\":%u,\"name\":", m ? "," : "", model->value);
                json_add_string(&json, model->name);
                json_add(&json, ",\"params\":[");
                for (uint8_t i = 0; i < model->count; i++)
                {
                    if (i)
                        json_add(&json, ",");
                    catalog_param(&json, &model->params[i], raw, count);
                }
                json_add(&json, "]}");
            }
            json_add(&json, "]}");
        }
        json_add(&json, "]}");
        if (json.used < json.size)
        {
            httpd_resp_set_type(req, "application/json");
            httpd_resp_set_hdr(req, "Cache-Control", "no-store");
            result = httpd_resp_send(req, json.text, (ssize_t)json.used);
        }
    }
    free(raw);
    free(json.text);
    if (result != ESP_OK)
        httpd_resp_send_500(req);
    return result;
}

// A new firmware from the app: written to the other app partition, started after a check
static esp_err_t ota_handler(httpd_req_t* req)
{
    const esp_partition_t* target = esp_ota_get_next_update_partition(NULL);
    const esp_app_desc_t* running = esp_app_get_description();
    esp_ota_handle_t ota = 0;
    char* chunk;
    size_t received = 0;
    uint8_t started = 0;
    esp_err_t err = ESP_OK;
    const char* problem = NULL;
    char prefix[32];

    if (!from_panel(req))
        return httpd_resp_send_err(req, HTTPD_403_FORBIDDEN, "Use the app");
    if (target == NULL)
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "This layout has no room for an update");
    if ((req->content_len < 1024) || (req->content_len > target->size))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Wrong size");
    chunk = heap_caps_malloc(OTA_CHUNK, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (chunk == NULL)
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "No memory");
    // the version starts with the edition and the board, as "tonex-ws43b-": only the same board is taken
    snprintf(prefix, sizeof(prefix), "%s", running->version);
    if (strrchr(prefix, '-') != NULL)
        strrchr(prefix, '-')[1] = 0;

    while ((received < req->content_len) && (problem == NULL))
    {
        int part = httpd_req_recv(req, chunk, MIN(OTA_CHUNK, req->content_len - received));

        if (part == HTTPD_SOCK_ERR_TIMEOUT)
            continue;
        if (part <= 0)
        {
            problem = "Connection lost";
            break;
        }
        if (!started)
        {
            // image header 24, segment header 8, then the description: its version at 16
            if ((part < 80) || (chunk[0] != 0xE9) || (strncmp(chunk + 48, prefix, strlen(prefix)) != 0))
            {
                problem = "Not a firmware for this controller";
                break;
            }
            err = esp_ota_begin(target, OTA_WITH_SEQUENTIAL_WRITES, &ota);
            if (err != ESP_OK)
            {
                problem = "Cannot start the update";
                break;
            }
            started = 1;
        }
        err = esp_ota_write(ota, chunk, (size_t)part);
        if (err != ESP_OK)
            problem = "Write failed";
        received += (size_t)part;
    }
    heap_caps_free(chunk);
    if (started && (problem != NULL))
        esp_ota_abort(ota);
    if ((problem == NULL) && ((err = esp_ota_end(ota)) != ESP_OK))
        problem = "The firmware did not pass the check";
    if ((problem == NULL) && (esp_ota_set_boot_partition(target) != ESP_OK))
        problem = "Cannot select the new firmware";
    if (problem != NULL)
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, problem);
    httpd_resp_send(req, "ok", 2);
    restart_soon();
    return ESP_OK;
}
#endif

void openrig_web_register(httpd_handle_t server)
{
    static const httpd_uri_t handlers[OPENRIG_WEB_HANDLERS] =
    {
#if CONFIG_TONEX_CONTROLLER_IK_STAGE
        // the page finds its own address, so the same page serves both editions
        { .uri = "/stage", .method = HTTP_GET, .handler = page_handler },
        { .uri = "/stage/state", .method = HTTP_GET, .handler = state_handler },
        { .uri = "/stage/set", .method = HTTP_POST, .handler = command_handler },
        { .uri = "/stage/ota", .method = HTTP_POST, .handler = ota_handler },
        { .uri = "/stage/catalog", .method = HTTP_GET, .handler = catalog_handler },
        { .uri = "/stage/backup", .method = HTTP_GET, .handler = backup_handler },
        { .uri = "/stage/restore", .method = HTTP_POST, .handler = restore_handler },
#else
        { .uri = "/openrig", .method = HTTP_GET, .handler = page_handler },
        { .uri = "/openrig/state", .method = HTTP_GET, .handler = state_handler },
        { .uri = "/openrig/set", .method = HTTP_POST, .handler = command_handler },
#endif
    };

    for (size_t index = 0; index < OPENRIG_WEB_HANDLERS; index++)
        httpd_register_uri_handler(server, &handlers[index]);
}
