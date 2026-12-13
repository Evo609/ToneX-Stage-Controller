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

#include "openrig_usb.h"

#include <stdio.h>
#include <string.h>

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/semphr.h"
#include "usb/midi_host.h"

#define OPENRIG_USB_TX_BUFFER_SIZE           256
#define OPENRIG_USB_ENCODED_BUFFER_SIZE      768
#define OPENRIG_PARAMETER_MIN_INTERVAL_MS    10
#define OPENRIG_HELLO_TIMEOUT_MS             500
#define OPENRIG_HELLO_RETRY_MS               1200
#define OPENRIG_SUBSCRIBE_INTERVAL_MS        1500

static const char *TAG = "openrig_usb";

typedef struct
{
    uint8_t pending;
    uint8_t value;
    uint32_t last_sent_ms;
} OpenRigPendingValue;

static midi_dev_hdl_t midi_device;
static QueueHandle_t input_queue;
static SemaphoreHandle_t state_mutex;
static OpenRigSnapshot snapshot;
static OpenRigSysexReassembler reassembler;
static OpenRigPendingValue pending_parameter[OPENRIG_PARAMETER_COUNT];
static OpenRigPendingValue pending_block_parameter[OPENRIG_BLOCK_COUNT][OPENRIG_BLOCK_PARAMETER_COUNT];
static uint8_t state_sync_requested;
static uint8_t connected;
static uint32_t last_hello_send_ms;
static uint32_t last_host_activity_ms;
static uint8_t pending_select_valid;
static uint8_t pending_select_slot;
static uint8_t pending_select_source;

static void openrig_usb_select_relative_from_source(int delta, uint8_t source);

static uint32_t openrig_now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000U);
}

static void openrig_format_sysex(char* output, size_t output_size, const uint8_t* data, size_t length)
{
    size_t offset = 0;

    if ((output == NULL) || (output_size == 0))
        return;

    output[0] = 0;
    for (size_t index = 0; (index < length) && ((offset + 3) < output_size); index++)
    {
        int written = snprintf(&output[offset], output_size - offset, "%02X%c", data[index],
                               (index + 1 == length) ? '\0' : ' ');
        if (written < 0)
            break;
        offset += (size_t)written;
    }
}

static esp_err_t openrig_send_locked(uint8_t command, const uint8_t* payload, size_t payload_length)
{
    uint8_t sysex[OPENRIG_USB_TX_BUFFER_SIZE];
    uint8_t usb[OPENRIG_USB_ENCODED_BUFFER_SIZE];
    size_t sysex_length;
    size_t usb_length;
    esp_err_t result;

    if (!connected || (midi_device == NULL))
        return ESP_ERR_INVALID_STATE;

    sysex_length = openrig_protocol_build_sysex(sysex, sizeof(sysex), command, payload, payload_length);
    if (sysex_length == 0)
        return ESP_ERR_INVALID_ARG;

    usb_length = openrig_protocol_encode_usb_midi(usb, sizeof(usb), sysex, sysex_length);
    if (usb_length == 0)
        return ESP_ERR_NO_MEM;

    openrig_format_sysex(snapshot.last_sent_sysex, sizeof(snapshot.last_sent_sysex), sysex, sysex_length);
    result = midi_host_data_tx_blocking(midi_device, usb, usb_length, 50);
    if (result == ESP_OK)
    {
        snapshot.sent_count++;
        last_host_activity_ms = openrig_now_ms();
    }
    else
    {
        snapshot.transport_error_count++;
        ESP_LOGE(TAG, "MIDI transmit failed: %s", esp_err_to_name(result));
    }
    return result;
}

static void openrig_message_callback(const uint8_t* message, size_t length, void* context)
{
    (void)context;

    if ((state_mutex == NULL) || (xSemaphoreTake(state_mutex, pdMS_TO_TICKS(100)) != pdTRUE))
        return;

    openrig_format_sysex(snapshot.last_received_sysex, sizeof(snapshot.last_received_sysex),
                         message, length);
    snapshot.received_count++;

    enum OpenRigParseResult parse_result = openrig_protocol_parse(&snapshot.protocol, message, length);
    if ((parse_result != OPENRIG_PARSE_OK) && (parse_result != OPENRIG_PARSE_IGNORED))
        snapshot.parse_error_count++;

    if (snapshot.protocol.hello_received)
    {
        snapshot.hello_status = snapshot.protocol.compatible ?
                                OPENRIG_HELLO_OK : OPENRIG_HELLO_INCOMPATIBLE;
        if (snapshot.protocol.compatible)
            state_sync_requested = 1;
    }

    snapshot.reassembly_overflow_count = reassembler.overflow_count;
    xSemaphoreGive(state_mutex);
}

static bool openrig_rx_callback(const uint8_t* data, size_t data_length, void* context)
{
    (void)context;
    openrig_reassembler_feed(&reassembler, data, data_length, openrig_message_callback, NULL);
    return true;
}

static void openrig_send_hello_locked(void)
{
    static const uint8_t controller_name[] = "Polar Max V1";
    uint8_t payload[5 + sizeof(controller_name) - 1];

    payload[0] = OPENRIG_PROTOCOL_MAJOR;
    payload[1] = OPENRIG_PROTOCOL_MINOR;
    payload[2] = OPENRIG_CONTROLLER_ROLE;
    payload[3] = OPENRIG_STREAM_TUNER;
    payload[4] = sizeof(controller_name) - 1;
    memcpy(&payload[5], controller_name, sizeof(controller_name) - 1);

    if (openrig_send_locked(OPENRIG_CMD_HELLO, payload, sizeof(payload)) == ESP_OK)
    {
        last_hello_send_ms = openrig_now_ms();
        snapshot.hello_status = OPENRIG_HELLO_WAITING;
    }
}

static void openrig_process_queue(void)
{
    tUSBMessage message;

    while ((input_queue != NULL) && (xQueueReceive(input_queue, &message, 0) == pdPASS))
    {
        switch (message.Command)
        {
            case USB_COMMAND_SET_PRESET:
                pending_select_source = OPENRIG_SELECT_SOURCE_MIDI_CONTROL;
                openrig_usb_select_preset((uint8_t)message.Payload);
                break;

            case USB_COMMAND_MODIFY_PARAMETER:
                openrig_usb_set_parameter((uint8_t)message.Payload, (uint8_t)message.PayloadFloat);
                break;

            case USB_COMMAND_REQUEST_TUNER:
                openrig_usb_set_tuner((uint8_t)message.Payload);
                break;

            default:
                break;
        }
    }
}

static void openrig_flush_pending_locked(uint32_t now)
{
    uint8_t payload[3];

    for (uint8_t parameter = OPENRIG_FIRST_PARAMETER_ID;
         parameter <= OPENRIG_LAST_PARAMETER_ID; parameter++)
    {
        OpenRigPendingValue* pending = &pending_parameter[parameter];
        if (pending->pending && ((now - pending->last_sent_ms) >= OPENRIG_PARAMETER_MIN_INTERVAL_MS))
        {
            payload[0] = parameter;
            payload[1] = pending->value;
            if (openrig_send_locked(OPENRIG_CMD_SET_PARAM, payload, 2) == ESP_OK)
            {
                pending->pending = 0;
                pending->last_sent_ms = now;
            }
        }
    }

    for (uint8_t block = 0; block < OPENRIG_BLOCK_COUNT; block++)
    {
        for (uint8_t parameter = 0; parameter < OPENRIG_BLOCK_PARAMETER_COUNT; parameter++)
        {
            OpenRigPendingValue* pending = &pending_block_parameter[block][parameter];
            if (pending->pending && ((now - pending->last_sent_ms) >= OPENRIG_PARAMETER_MIN_INTERVAL_MS))
            {
                payload[0] = block;
                payload[1] = parameter;
                payload[2] = pending->value;
                if (openrig_send_locked(OPENRIG_CMD_BLOCK_SET_PARAM, payload, 3) == ESP_OK)
                {
                    pending->pending = 0;
                    pending->last_sent_ms = now;
                }
            }
        }
    }
}

void openrig_usb_init(class_driver_t* driver_obj, uint16_t vendor_id, uint16_t product_id,
                      uint16_t interface_index, QueueHandle_t comms_queue)
{
    (void)driver_obj;
    midi_host_device_config_t device_config =
    {
        .connection_timeout_ms = 1000,
        .out_buffer_size = 768,
        .in_buffer_size = 512,
        .user_arg = NULL,
        .event_cb = NULL,
        .data_cb = openrig_rx_callback
    };

    if (state_mutex == NULL)
        state_mutex = xSemaphoreCreateMutex();
    if (state_mutex == NULL)
    {
        ESP_LOGE(TAG, "State mutex allocation failed");
        return;
    }

    memset(&snapshot, 0, sizeof(snapshot));
    memset(&pending_parameter, 0, sizeof(pending_parameter));
    memset(&pending_block_parameter, 0, sizeof(pending_block_parameter));
    openrig_protocol_state_init(&snapshot.protocol);
    openrig_reassembler_init(&reassembler);
    input_queue = comms_queue;
    state_sync_requested = 0;
    pending_select_valid = 0;
    pending_select_source = OPENRIG_SELECT_SOURCE_NONE;
    last_hello_send_ms = 0;
    last_host_activity_ms = 0;

    if (!midi_host_is_installed())
        ESP_ERROR_CHECK(midi_host_install(NULL));

    if (midi_host_open(vendor_id, product_id, interface_index, &device_config, &midi_device) != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to open OpenRig MIDI interface");
        return;
    }

    connected = 1;
    snapshot.connected = 1;
}

void openrig_usb_deinit(void)
{
    if (midi_device != NULL)
        midi_host_close(midi_device);
    midi_device = NULL;
    connected = 0;

    if (state_mutex != NULL)
    {
        xSemaphoreTake(state_mutex, portMAX_DELAY);
        snapshot.connected = 0;
        snapshot.hello_status = OPENRIG_HELLO_NOT_STARTED;
        openrig_protocol_state_init(&snapshot.protocol);
        xSemaphoreGive(state_mutex);
    }
}

void openrig_usb_handle(class_driver_t* driver_obj)
{
    uint32_t now;

    (void)driver_obj;
    openrig_process_queue();

    if ((state_mutex == NULL) || (xSemaphoreTake(state_mutex, pdMS_TO_TICKS(25)) != pdTRUE))
        return;

    now = openrig_now_ms();

    if (!connected)
    {
        xSemaphoreGive(state_mutex);
        return;
    }

    if (!snapshot.protocol.hello_received)
    {
        if ((last_hello_send_ms == 0) || ((now - last_hello_send_ms) >= OPENRIG_HELLO_RETRY_MS))
            openrig_send_hello_locked();
        else if ((last_hello_send_ms != 0) &&
                 ((now - last_hello_send_ms) >= OPENRIG_HELLO_TIMEOUT_MS))
            snapshot.hello_status = OPENRIG_HELLO_TIMEOUT;
    }
    else if (snapshot.protocol.compatible)
    {
        if (state_sync_requested)
        {
            openrig_send_locked(OPENRIG_CMD_PRESETS_GET, NULL, 0);
            openrig_send_locked(OPENRIG_CMD_BLOCKS_GET, NULL, 0);
            openrig_send_locked(OPENRIG_CMD_PARAMS_GET, NULL, 0);
            state_sync_requested = 0;
        }

        openrig_flush_pending_locked(now);

        if (pending_select_valid)
        {
            uint8_t slot = pending_select_slot;
            if (openrig_send_locked(OPENRIG_CMD_SELECT_PRESET, &slot, 1) == ESP_OK)
            {
                pending_select_valid = 0;
                snapshot.select_count++;
                snapshot.last_select_source = pending_select_source;
                snapshot.last_select_slot = slot;
                pending_select_source = OPENRIG_SELECT_SOURCE_NONE;
            }
        }

        if ((now - last_host_activity_ms) >= OPENRIG_SUBSCRIBE_INTERVAL_MS)
        {
            uint8_t streams = ((snapshot.protocol.features & OPENRIG_FEATURE_TUNER) != 0) ?
                              OPENRIG_STREAM_TUNER : 0;
            if (openrig_send_locked(OPENRIG_CMD_SUBSCRIBE, &streams, 1) == ESP_OK)
            {
                snapshot.subscribe_count++;
            }
        }
    }

    xSemaphoreGive(state_mutex);
}

void openrig_usb_select_preset(uint8_t slot)
{
    uint8_t payload = slot;

    if (slot >= OPENRIG_PRESET_COUNT || !connected || state_mutex == NULL)
        return;
    if (xSemaphoreTake(state_mutex, pdMS_TO_TICKS(250)) != pdTRUE)
        return;

    snapshot.protocol.active_slot = slot;
    pending_select_slot = payload;
    if (pending_select_source == OPENRIG_SELECT_SOURCE_NONE)
        pending_select_source = OPENRIG_SELECT_SOURCE_TOUCH;
    pending_select_valid = 1;
    xSemaphoreGive(state_mutex);
}

void openrig_usb_select_relative(int delta)
{
    openrig_usb_select_relative_from_source(delta, OPENRIG_SELECT_SOURCE_TOUCH);
}

void openrig_usb_footswitch_select_relative(int delta)
{
    openrig_usb_select_relative_from_source(delta, OPENRIG_SELECT_SOURCE_FOOTSWITCH);
}

static void openrig_usb_select_relative_from_source(int delta, uint8_t source)
{
    uint8_t start;
    uint8_t current;
    uint8_t preset;

    if (state_mutex == NULL || xSemaphoreTake(state_mutex, pdMS_TO_TICKS(100)) != pdTRUE)
        return;

    current = snapshot.protocol.active_slot;
    start = current;
    for (uint8_t attempts = 0; attempts < OPENRIG_PRESET_COUNT; attempts++)
    {
        int next = (int)current + delta;
        if (next < 0)
            next += OPENRIG_PRESET_COUNT;
        if (next >= OPENRIG_PRESET_COUNT)
            next -= OPENRIG_PRESET_COUNT;
        current = (uint8_t)next;

        if (((snapshot.protocol.preset[current].flags & 1U) != 0) ||
            (snapshot.protocol.preset[current].name[0] != 0))
        {
            preset = current;
            pending_select_source = source;
            xSemaphoreGive(state_mutex);
            openrig_usb_select_preset(preset);
            return;
        }

        if (current == start)
            break;
    }
    xSemaphoreGive(state_mutex);
}

void openrig_usb_set_parameter(uint8_t parameter, uint8_t value)
{
    if ((parameter >= OPENRIG_PARAMETER_COUNT) || (value > 127) || state_mutex == NULL)
        return;
    if (xSemaphoreTake(state_mutex, pdMS_TO_TICKS(100)) != pdTRUE)
        return;

    snapshot.protocol.parameters[parameter] = value;
    snapshot.protocol.parameter_valid[parameter] = 1;
    pending_parameter[parameter].pending = 1;
    pending_parameter[parameter].value = value;
    xSemaphoreGive(state_mutex);
}

void openrig_usb_set_tuner(uint8_t enabled)
{
    openrig_usb_set_parameter(30, enabled ? 127 : 0);
}

void openrig_usb_toggle_tuner(void)
{
    uint8_t enabled = 0;

    if (state_mutex == NULL || xSemaphoreTake(state_mutex, pdMS_TO_TICKS(100)) != pdTRUE)
        return;
    enabled = snapshot.protocol.parameters[30] >= 64;
    xSemaphoreGive(state_mutex);
    openrig_usb_set_tuner(!enabled);
}

void openrig_usb_set_block_enabled(uint8_t block, uint8_t enabled)
{
    uint8_t payload[2];

    if ((block >= OPENRIG_BLOCK_COUNT) || state_mutex == NULL)
        return;
    if (xSemaphoreTake(state_mutex, pdMS_TO_TICKS(100)) != pdTRUE)
        return;

    if (enabled)
        snapshot.protocol.block[block].flags |= 1U;
    else
        snapshot.protocol.block[block].flags &= (uint8_t)~1U;
    payload[0] = block;
    payload[1] = enabled != 0;
    if (snapshot.protocol.compatible)
        openrig_send_locked(OPENRIG_CMD_BLOCK_SET_ENABLE, payload, sizeof(payload));
    xSemaphoreGive(state_mutex);
}

void openrig_usb_set_block_parameter(uint8_t block, uint8_t parameter, uint8_t value)
{
    if ((block >= OPENRIG_BLOCK_COUNT) || (parameter >= OPENRIG_BLOCK_PARAMETER_COUNT) ||
        (value > 127) || state_mutex == NULL)
        return;
    if (xSemaphoreTake(state_mutex, pdMS_TO_TICKS(100)) != pdTRUE)
        return;

    snapshot.protocol.block[block].parameter[parameter] = value;
    pending_block_parameter[block][parameter].pending = 1;
    pending_block_parameter[block][parameter].value = value;
    xSemaphoreGive(state_mutex);
}

void openrig_usb_get_snapshot(OpenRigSnapshot* result)
{
    if (result == NULL)
        return;
    if ((state_mutex == NULL) || (xSemaphoreTake(state_mutex, pdMS_TO_TICKS(100)) != pdTRUE))
    {
        memset(result, 0, sizeof(*result));
        return;
    }

    memcpy(result, &snapshot, sizeof(*result));
    result->free_heap = esp_get_free_heap_size();
    result->free_psram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    result->reset_reason = (int)esp_reset_reason();
    xSemaphoreGive(state_mutex);
}

uint8_t openrig_usb_ready(void)
{
    uint8_t ready = 0;

    if ((state_mutex != NULL) && (xSemaphoreTake(state_mutex, pdMS_TO_TICKS(20)) == pdTRUE))
    {
        ready = connected && snapshot.protocol.hello_received && snapshot.protocol.compatible;
        xSemaphoreGive(state_mutex);
    }
    return ready;
}
