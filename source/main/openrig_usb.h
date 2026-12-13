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

#ifndef _OPENRIG_USB_H
#define _OPENRIG_USB_H

#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "usb_comms.h"
#include "openrig_protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

#define OPENRIG_DIAGNOSTIC_SYSEX_TEXT  192

enum OpenRigHelloStatus
{
    OPENRIG_HELLO_NOT_STARTED,
    OPENRIG_HELLO_WAITING,
    OPENRIG_HELLO_OK,
    OPENRIG_HELLO_TIMEOUT,
    OPENRIG_HELLO_INCOMPATIBLE
};

enum OpenRigSelectSource
{
    OPENRIG_SELECT_SOURCE_NONE,
    OPENRIG_SELECT_SOURCE_TOUCH,
    OPENRIG_SELECT_SOURCE_FOOTSWITCH,
    OPENRIG_SELECT_SOURCE_MIDI_CONTROL
};

typedef struct
{
    OpenRigProtocolState protocol;
    char last_sent_sysex[OPENRIG_DIAGNOSTIC_SYSEX_TEXT];
    char last_received_sysex[OPENRIG_DIAGNOSTIC_SYSEX_TEXT];
    uint32_t sent_count;
    uint32_t received_count;
    uint32_t parse_error_count;
    uint32_t reassembly_overflow_count;
    uint32_t transport_error_count;
    uint32_t subscribe_count;
    uint32_t select_count;
    uint8_t last_select_source;
    uint8_t last_select_slot;
    uint32_t free_heap;
    uint32_t free_psram;
    int reset_reason;
    uint8_t connected;
    uint8_t hello_status;
} OpenRigSnapshot;

void openrig_usb_init(class_driver_t* driver_obj, uint16_t vendor_id, uint16_t product_id,
                      uint16_t interface_index, QueueHandle_t comms_queue);
void openrig_usb_deinit(void);
void openrig_usb_handle(class_driver_t* driver_obj);

void openrig_usb_select_preset(uint8_t slot);
void openrig_usb_select_relative(int delta);
void openrig_usb_footswitch_select_relative(int delta);
void openrig_usb_set_parameter(uint8_t parameter, uint8_t value);
void openrig_usb_set_tuner(uint8_t enabled);
void openrig_usb_toggle_tuner(void);
void openrig_usb_set_block_enabled(uint8_t block, uint8_t enabled);
void openrig_usb_set_block_parameter(uint8_t block, uint8_t parameter, uint8_t value);
void openrig_usb_get_snapshot(OpenRigSnapshot* snapshot);
uint8_t openrig_usb_ready(void);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
