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

#ifndef _OPENRIG_SESSION_H
#define _OPENRIG_SESSION_H

#include <stddef.h>
#include <stdint.h>

#include "openrig_protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

#define OPENRIG_SESSION_HELLO_TIMEOUT_MS     500
#define OPENRIG_SESSION_HELLO_RETRY_MS       1000
#define OPENRIG_SESSION_KEEPALIVE_MS         1500
#define OPENRIG_TUNER_PARAMETER_ID           30

enum OpenRigHelloStatus
{
    OPENRIG_HELLO_NOT_STARTED,
    OPENRIG_HELLO_WAITING,
    OPENRIG_HELLO_OK,
    OPENRIG_HELLO_TIMEOUT,
    OPENRIG_HELLO_INCOMPATIBLE
};

// Returns 0 on success. Called for every command the session decides to send.
typedef int (*OpenRigSendFn)(uint8_t command, const uint8_t* payload, size_t length, void* context);

/*
 Minimal controller-role session. The only traffic it generates is:
   - HELLO (streams 0) until HELLO_REPLY arrives
   - one PRESETS_GET after a compatible HELLO_REPLY (preset names)
   - SELECT_PRESET when a step is requested
   - SET_PARAM 30 + SUBSCRIBE when the tuner is toggled
   - SUBSCRIBE keep-alive, only while the tuner is open
 The only received messages that cause a send are pedal-side tuner on/off
 changes, which are followed by one SUBSCRIBE so the tuner stream matches.
*/
typedef struct
{
    OpenRigProtocolState protocol;
    uint8_t hello_status;
    uint32_t hello_sent_ms;
    uint8_t hello_sent;
    uint8_t presets_requested;

    uint8_t select_pending;
    uint8_t select_slot;

    uint8_t tuner_on;
    uint8_t tuner_change_pending;
    uint8_t subscribe_pending;
    uint32_t last_tx_ms;

    uint32_t sent_count;
    uint32_t received_count;
} OpenRigSession;

void openrig_session_init(OpenRigSession* session);
void openrig_session_on_message(OpenRigSession* session, const uint8_t* message, size_t length);
void openrig_session_tick(OpenRigSession* session, uint32_t now_ms, OpenRigSendFn send, void* context);

uint8_t openrig_session_ready(const OpenRigSession* session);
void openrig_session_step_preset(OpenRigSession* session, int delta);
void openrig_session_set_tuner(OpenRigSession* session, uint8_t enabled);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
