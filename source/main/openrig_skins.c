/*
 Amp and pedal pictures for presets, and the settings of the OpenRig UI.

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

#include "openrig_skins.h"

#include <stddef.h>
#include <string.h>

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_partition.h"
#include "nvs.h"

#include "openrig_buttons.h"
#include "openrig_lang.h"
#include "openrig_protocol.h"

// Written by skin_images/16bit/build_skins.py: a table of offset and size, then LVGL images
#define PARTITION_TYPE          0x40
#define PARTITION_NAME          "skins"
#define TOC_ENTRIES             100
#define IMAGE_MAX_SIZE          1024
#define BYTES_PER_PIXEL         LV_IMG_PX_SIZE_ALPHA_BYTE

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
// a settings blob of its own: it has 20 presets, and nothing of the OpenRig edition may be taken for it
#define SETTINGS_NAMESPACE      "tonexstage"
#define DEFAULT_RIGHT_HOLD      OPENRIG_ACTION_NONE
#else
#define SETTINGS_NAMESPACE      "openrig"
#define DEFAULT_RIGHT_HOLD      OPENRIG_ACTION_TUNER
#endif
#if CONFIG_TONEX_CONTROLLER_IK_STAGE && CONFIG_TONEX_CONTROLLER_DISPLAY_SMALL
// 1.0.6 on the 1.69 saved without reading back, with the switches the other way round: start afresh
#define SETTINGS_KEY            "ui169"
#else
#define SETTINGS_KEY            "ui"
#endif
#define SETTINGS_VERSION        4
#define SETTINGS_SIZE_1         offsetof(Settings, hold_seconds)
#define SETTINGS_SIZE_2         offsetof(Settings, input)
#define SETTINGS_SIZE_3         offsetof(Settings, language)
#define INPUT_COUNT             16
#define HOLD_SECONDS            3

typedef struct
{
    uint32_t offset;
    uint32_t size;
} TocEntry;

typedef struct
{
    uint8_t version;
    uint8_t swap_footswitches;
    uint8_t skin[OPENRIG_PRESET_COUNT];
    // since version 2
    uint8_t hold_seconds;
    uint8_t button[OPENRIG_BUTTON_COUNT];
    // since version 3: left, right
    uint8_t input[2];
    // since version 4
    uint8_t language;
} Settings;

static const char* TAG = "openrig_skins";

static TocEntry toc[TOC_ENTRIES];
static uint8_t skin_count;
static const uint8_t* skin_data;
static esp_partition_mmap_handle_t skin_map;

static const uint8_t default_switch[OPENRIG_BUTTON_PROGRAM] =
{
    OPENRIG_ACTION_PREVIOUS, OPENRIG_ACTION_NONE, OPENRIG_ACTION_NEXT, DEFAULT_RIGHT_HOLD
};

static Settings settings =
{
    .version = SETTINGS_VERSION,
    .hold_seconds = HOLD_SECONDS,
    .button =
    {
        OPENRIG_ACTION_PREVIOUS, OPENRIG_ACTION_NONE, OPENRIG_ACTION_NEXT, DEFAULT_RIGHT_HOLD,
        [OPENRIG_BUTTON_PROGRAM ... (OPENRIG_BUTTON_COUNT - 1)] = OPENRIG_ACTION_DEFAULT
    },
    .input = { 0, 1 }
};
static uint8_t settings_changed;

static void load_settings(void)
{
    Settings stored;
    size_t size = sizeof(stored);
    nvs_handle_t handle;

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
    // an amp on Stage from the start: the pictures of the pedals around it need one
    memset(settings.skin, 0, sizeof(settings.skin));
#else
    memset(settings.skin, OPENRIG_SKIN_NONE, sizeof(settings.skin));
#endif
    if (nvs_open(SETTINGS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK)
        return;
    if (nvs_get_blob(handle, SETTINGS_KEY, &stored, &size) == ESP_OK)
    {
        if ((size == sizeof(stored)) && (stored.version == SETTINGS_VERSION))
            settings = stored;
        else if (((size == SETTINGS_SIZE_1) && (stored.version == 1)) ||
                 ((size == SETTINGS_SIZE_2) && (stored.version == 2)) ||
                 ((size == SETTINGS_SIZE_3) && (stored.version == 3)))
        {
            // what came later keeps its defaults
            memcpy(&settings, &stored, size);
            settings.version = SETTINGS_VERSION;
        }
    }
    nvs_close(handle);
}

static void load_table(void)
{
    const esp_partition_t* partition = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, PARTITION_TYPE,
                                                                PARTITION_NAME);
    uint32_t end = sizeof(toc);
    uint8_t count = 0;

    if ((partition == NULL) || (esp_partition_read(partition, 0, toc, sizeof(toc)) != ESP_OK))
        return;

    // an erased partition reads as 0xFF
    while ((count < TOC_ENTRIES) && (toc[count].size > sizeof(lv_img_header_t)) &&
           (toc[count].offset >= sizeof(toc)) && (toc[count].offset < partition->size) &&
           (toc[count].size <= (partition->size - toc[count].offset)))
    {
        if ((toc[count].offset + toc[count].size) > end)
            end = toc[count].offset + toc[count].size;
        count++;
    }

    if ((count > 0) && (esp_partition_mmap(partition, 0, end, ESP_PARTITION_MMAP_DATA, (const void**)&skin_data,
                                           &skin_map) == ESP_OK))
        skin_count = count;
    ESP_LOGI(TAG, "%u pictures", skin_count);
}

void openrig_skins_init(void)
{
    load_settings();
    load_table();
}

uint8_t openrig_skins_count(void)
{
    return skin_count;
}

static uint16_t read_pixel(const uint8_t* pixel)
{
    return (uint16_t)(pixel[0] | (pixel[1] << 8));
}

// Average of the source pixels under each target pixel, weighted by their alpha
static void scale_down(const uint8_t* source, uint32_t source_w, uint32_t source_h, uint8_t* target,
                       uint32_t target_w, uint32_t target_h)
{
    for (uint32_t y = 0; y < target_h; y++)
    {
        uint32_t y0 = (y * source_h) / target_h;
        uint32_t y1 = ((y + 1) * source_h + target_h - 1) / target_h;

        for (uint32_t x = 0; x < target_w; x++)
        {
            uint32_t x0 = (x * source_w) / target_w;
            uint32_t x1 = ((x + 1) * source_w + target_w - 1) / target_w;
            uint32_t red = 0;
            uint32_t green = 0;
            uint32_t blue = 0;
            uint32_t alpha = 0;
            uint16_t pixel = 0;

            for (uint32_t sy = y0; sy < y1; sy++)
            {
                const uint8_t* from = &source[((sy * source_w) + x0) * BYTES_PER_PIXEL];

                for (uint32_t sx = x0; sx < x1; sx++, from += BYTES_PER_PIXEL)
                {
                    uint16_t color = read_pixel(from);

                    red += (color >> 11) * from[2];
                    green += ((color >> 5) & 0x3F) * from[2];
                    blue += (color & 0x1F) * from[2];
                    alpha += from[2];
                }
            }

            if (alpha > 0)
                pixel = (uint16_t)((((red + (alpha / 2)) / alpha) << 11) | (((green + (alpha / 2)) / alpha) << 5) |
                                   ((blue + (alpha / 2)) / alpha));
#if LV_COLOR_16_SWAP
            // the small displays take the bytes the other way round
            *target++ = (uint8_t)(pixel >> 8);
            *target++ = (uint8_t)pixel;
#else
            *target++ = (uint8_t)pixel;
            *target++ = (uint8_t)(pixel >> 8);
#endif
            *target++ = (uint8_t)(alpha / ((y1 - y0) * (x1 - x0)));
        }
    }
}

static uint16_t failure_count;
static uint8_t failure_reason;
static uint8_t failure_index;

void openrig_skin_failures(uint16_t* count, uint8_t* reason, uint8_t* index)
{
    *count = failure_count;
    *reason = failure_reason;
    *index = failure_index;
}

static uint8_t failed(uint8_t index, uint8_t reason)
{
    failure_count++;
    failure_reason = reason;
    failure_index = index;
    return 0;
}

uint8_t openrig_skin_load(OpenRigSkin* skin, uint8_t index, uint16_t max_width, uint16_t max_height)
{
    lv_img_header_t header;
    uint32_t width;
    uint32_t height;
    uint32_t size;

    if (skin->valid && (skin->index == index))
        return 1;
    skin->valid = 0;
    if (index >= skin_count)
        return failed(index, 1);

    memcpy(&header, &skin_data[toc[index].offset], sizeof(header));
    if ((header.cf != LV_IMG_CF_TRUE_COLOR_ALPHA) || (header.w == 0) || (header.h == 0) ||
        (header.w > IMAGE_MAX_SIZE) || (header.h > IMAGE_MAX_SIZE) ||
        ((sizeof(header) + (header.w * header.h * BYTES_PER_PIXEL)) > toc[index].size))
        return failed(index, 2);

    width = header.w;
    height = header.h;
    if (width > max_width)
    {
        height = (height * max_width) / width;
        width = max_width;
    }
    if (height > max_height)
    {
        width = (width * max_height) / height;
        height = max_height;
    }
    if ((width == 0) || (height == 0))
        return 0;

    size = width * height * BYTES_PER_PIXEL;
    if (size > skin->capacity)
    {
        heap_caps_free(skin->data);
        skin->capacity = 0;
        skin->data = heap_caps_malloc(size, MALLOC_CAP_SPIRAM);
        if (skin->data == NULL)
            return failed(index, 3);
        skin->capacity = size;
    }

    scale_down(&skin_data[toc[index].offset + sizeof(header)], header.w, header.h, skin->data, width, height);
    skin->image.header = header;
    skin->image.header.w = width;
    skin->image.header.h = height;
    skin->image.data = skin->data;
    skin->image.data_size = size;
    skin->index = index;
    skin->valid = 1;
    lv_img_cache_invalidate_src(&skin->image);
    return 1;
}

void openrig_skin_free(OpenRigSkin* skin)
{
    lv_img_cache_invalidate_src(&skin->image);
    heap_caps_free(skin->data);
    memset(skin, 0, sizeof(*skin));
}

uint8_t openrig_settings_skin(uint8_t slot)
{
    return (slot < OPENRIG_PRESET_COUNT) ? settings.skin[slot] : OPENRIG_SKIN_NONE;
}

void openrig_settings_set_skin(uint8_t slot, uint8_t index)
{
    if ((slot < OPENRIG_PRESET_COUNT) && (settings.skin[slot] != index))
    {
        settings.skin[slot] = index;
        settings_changed = 1;
    }
}

uint8_t openrig_settings_swap_footswitches(void)
{
    return settings.swap_footswitches != 0;
}

void openrig_settings_set_swap_footswitches(uint8_t swap)
{
    settings.swap_footswitches = swap ? 1 : 0;
    settings_changed = 1;
}

uint8_t openrig_settings_button(uint8_t button)
{
    return (button < OPENRIG_BUTTON_COUNT) ? settings.button[button] : OPENRIG_ACTION_NONE;
}

void openrig_settings_set_button(uint8_t button, uint8_t action)
{
    if ((button < OPENRIG_BUTTON_COUNT) && (settings.button[button] != action))
    {
        settings.button[button] = action;
        settings_changed = 1;
    }
}

void openrig_settings_reset_buttons(void)
{
    memcpy(settings.button, default_switch, sizeof(default_switch));
    memset(&settings.button[OPENRIG_BUTTON_PROGRAM], OPENRIG_ACTION_DEFAULT,
           OPENRIG_BUTTON_COUNT - OPENRIG_BUTTON_PROGRAM);
    settings.hold_seconds = HOLD_SECONDS;
    settings_changed = 1;
}

uint8_t openrig_settings_hold_seconds(void)
{
    return ((settings.hold_seconds >= 1) && (settings.hold_seconds <= 3)) ? settings.hold_seconds : HOLD_SECONDS;
}

void openrig_settings_set_hold_seconds(uint8_t seconds)
{
    if ((seconds >= 1) && (seconds <= 3) && (seconds != settings.hold_seconds))
    {
        settings.hold_seconds = seconds;
        settings_changed = 1;
    }
}

uint8_t openrig_settings_language(void)
{
    return (settings.language < OPENRIG_LANG_COUNT) ? settings.language : OPENRIG_LANG_EN;
}

void openrig_settings_set_language(uint8_t language)
{
    if ((language < OPENRIG_LANG_COUNT) && (settings.language != language))
    {
        settings.language = language;
        settings_changed = 1;
    }
}

uint8_t openrig_settings_input(uint8_t right)
{
    uint8_t input = settings.input[right ? 1 : 0];

    return (input < INPUT_COUNT) ? input : (right ? 1 : 0);
}

void openrig_settings_set_input(uint8_t right, uint8_t input)
{
    uint8_t before = openrig_settings_input(right);

    if ((input >= INPUT_COUNT) || (input == before))
        return;
    if (openrig_settings_input(!right) == input)
        settings.input[right ? 0 : 1] = before;
    settings.input[right ? 1 : 0] = input;
    settings_changed = 1;
}

void openrig_settings_save(void)
{
    nvs_handle_t handle;

    if (!settings_changed)
        return;
    settings_changed = 0;

    if (nvs_open(SETTINGS_NAMESPACE, NVS_READWRITE, &handle) != ESP_OK)
    {
        ESP_LOGE(TAG, "Settings not saved");
        return;
    }
    if ((nvs_set_blob(handle, SETTINGS_KEY, &settings, sizeof(settings)) != ESP_OK) || (nvs_commit(handle) != ESP_OK))
        ESP_LOGE(TAG, "Settings not saved");
    nvs_close(handle);
}
