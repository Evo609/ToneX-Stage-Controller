/*
 Copyright (C) 2026  buzzyc (fork of TonexOneController by Greg Smith)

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
#define OPENRIG_SESSION_EDIT_INTERVAL_MS     10
#define OPENRIG_SESSION_SELECT_TIMEOUT_MS    1000        // no BLOCKS after SELECT_PRESET: ask for them
#define OPENRIG_SESSION_SELECT_RETRY_MS      300         // after a refusal
#define OPENRIG_SESSION_SELECT_TRIES         3
#define OPENRIG_SESSION_PULSE_MS             60
#define OPENRIG_SESSION_RESYNC_MS            1000
#define OPENRIG_SESSION_CLIP_HOLD_MS         1500
#define OPENRIG_TUNER_PARAMETER_ID           30
#define OPENRIG_SESSION_LOOPER_QUEUE         8
#define OPENRIG_SESSION_EDIT_PARAMETER_COUNT (OPENRIG_LAST_PARAMETER_ID - OPENRIG_FIRST_PARAMETER_ID + 1)
#define OPENRIG_SESSION_EDIT_COUNT           (OPENRIG_SESSION_EDIT_PARAMETER_COUNT + OPENRIG_BLOCK_COUNT + \
                                               (OPENRIG_BLOCK_COUNT * OPENRIG_BLOCK_PARAMETER_COUNT))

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
   - PRESETS_GET after a compatible HELLO_REPLY (preset names), once a second until it is answered
   - BLOCKS_GET / PARAMS_GET when the UI asks, and when they stay unknown for a second
   - SELECT_PRESET when a preset change is requested, again when the pedal did not follow
   - controller edits, coalesced and rate-limited per value
   - SET_PARAM 30 + SUBSCRIBE when the tuner is toggled
   - LOOPER commands, and its state stream while the looper view is open
   - SUBSCRIBE with a keep-alive, while the tuner, the looper view or the meters are on
 The only received messages that cause a send are pedal-side tuner on/off
 changes, which are followed by one SUBSCRIBE so the tuner stream matches.
*/
// SELECT_PRESET is not acknowledged: the BLOCKS that follow a change tell which preset plays
enum OpenRigSelectState
{
    OPENRIG_SELECT_IDLE,
    OPENRIG_SELECT_SENT,        // waiting for the BLOCKS of the new preset
    OPENRIG_SELECT_REFUSED,     // the pedal was busy, send it again later
    OPENRIG_SELECT_CHECK        // BLOCKS_GET sent to learn what really plays
};

typedef struct
{
    OpenRigProtocolState protocol;
    uint8_t hello_status;
    uint32_t hello_sent_ms;
    uint8_t hello_sent;
    uint32_t presets_sent_ms;
    uint8_t presets_requested;
    uint32_t resync_ms;
    uint8_t blocks_get_pending;
    uint8_t params_get_pending;

    uint8_t select_pending;
    uint8_t select_slot;
    uint8_t select_state;
    uint8_t select_tries;
    uint32_t select_ms;
    int8_t early_steps;         // presses before the preset list arrived
    uint8_t early_wrap;

    uint8_t tuner_on;
    uint8_t tuner_change_pending;
    uint8_t subscribe_pending;
    uint32_t last_tx_ms;

    uint8_t meters_on;
    uint8_t clip_in_seen;       // set by METERS, dated by the next tick
    uint8_t clip_out_seen;
    uint8_t clip_in;            // shown for OPENRIG_SESSION_CLIP_HOLD_MS
    uint8_t clip_out;
    uint32_t clip_in_ms;
    uint32_t clip_out_ms;

    uint8_t looper_view;
    uint8_t looper_queue[OPENRIG_SESSION_LOOPER_QUEUE][3];
    uint8_t looper_queued;

    uint8_t parameter_pending[OPENRIG_PARAMETER_COUNT];
    uint32_t parameter_last_tx_ms[OPENRIG_PARAMETER_COUNT];
    uint8_t parameter_last_tx_valid[OPENRIG_PARAMETER_COUNT];
    uint8_t block_enable_pending[OPENRIG_BLOCK_COUNT];
    uint8_t block_enable_value[OPENRIG_BLOCK_COUNT];
    uint32_t block_enable_last_tx_ms[OPENRIG_BLOCK_COUNT];
    uint8_t block_enable_last_tx_valid[OPENRIG_BLOCK_COUNT];
    uint8_t block_parameter_pending[OPENRIG_BLOCK_COUNT][OPENRIG_BLOCK_PARAMETER_COUNT];
    uint8_t block_parameter_value[OPENRIG_BLOCK_COUNT][OPENRIG_BLOCK_PARAMETER_COUNT];
    uint32_t block_parameter_last_tx_ms[OPENRIG_BLOCK_COUNT][OPENRIG_BLOCK_PARAMETER_COUNT];
    uint8_t block_parameter_last_tx_valid[OPENRIG_BLOCK_COUNT][OPENRIG_BLOCK_PARAMETER_COUNT];
    uint8_t edit_cursor;

    uint8_t pulse_parameter;    // a press (127) and its release (0)
    uint8_t pulse_state;
    uint32_t pulse_ms;

    uint32_t sent_count;
    uint32_t received_count;
} OpenRigSession;

void openrig_session_init(OpenRigSession* session);
void openrig_session_on_message(OpenRigSession* session, const uint8_t* message, size_t length);
void openrig_session_tick(OpenRigSession* session, uint32_t now_ms, OpenRigSendFn send, void* context);

uint8_t openrig_session_ready(const OpenRigSession* session);
void openrig_session_step_preset(OpenRigSession* session, int delta);
// As above; with wrap 0 it stops at the first / last filled preset.
void openrig_session_step_preset_wrap(OpenRigSession* session, int delta, uint8_t wrap);
void openrig_session_select_preset(OpenRigSession* session, uint8_t slot);
void openrig_session_request_blocks(OpenRigSession* session);
void openrig_session_request_parameters(OpenRigSession* session);
void openrig_session_set_parameter(OpenRigSession* session, uint8_t parameter, uint8_t value);
// For a trigger: sends 127 and a moment later 0
void openrig_session_pulse_parameter(OpenRigSession* session, uint8_t parameter);
void openrig_session_set_block_enabled(OpenRigSession* session, uint8_t block, uint8_t enabled);
void openrig_session_toggle_block_enabled(OpenRigSession* session, uint8_t block);
void openrig_session_set_block_parameter(OpenRigSession* session, uint8_t block, uint8_t index,
                                          uint8_t value);
void openrig_session_set_tuner(OpenRigSession* session, uint8_t enabled);
// Streams the levels, for clip_in and clip_out
void openrig_session_set_meters(OpenRigSession* session, uint8_t on);
void openrig_session_set_looper_view(OpenRigSession* session, uint8_t open);
void openrig_session_looper(OpenRigSession* session, uint8_t op, uint8_t loop, uint8_t value);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
