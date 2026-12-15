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

#include "openrig_session.h"

#include <string.h>

#define PARAMETER_LIMITER       42
#define CLIP_LEVEL_IN           126         // -0.5 dBFS
#define CLIP_LEVEL_OUT          127         // 0 dBFS

#ifdef OPENRIG_CONTROLLER_NAME
static const uint8_t controller_name[] = OPENRIG_CONTROLLER_NAME;
#else
static const uint8_t controller_name[] = "Polar Max V1";
#endif

static int openrig_session_send(OpenRigSession* session, uint32_t now_ms, OpenRigSendFn send,
                                void* context, uint8_t command, const uint8_t* payload, size_t length)
{
    if (send(command, payload, length, context) != 0)
        return -1;

    session->sent_count++;
    session->last_tx_ms = now_ms;
    return 0;
}

static uint8_t openrig_session_streams(const OpenRigSession* session)
{
    return (session->tuner_on ? OPENRIG_STREAM_TUNER : 0) |
           (session->meters_on ? OPENRIG_STREAM_METERS : 0) |
           (session->looper_view ? OPENRIG_STREAM_LOOPER : 0);
}

static uint8_t openrig_session_selecting(const OpenRigSession* session)
{
    return session->select_pending || (session->select_state != OPENRIG_SELECT_IDLE);
}

// Shows the preset at once and forgets what belonged to the one before
static void openrig_session_show_slot(OpenRigSession* session, uint8_t slot)
{
    session->protocol.active_slot = slot;
    session->protocol.blocks_known = 0;
    session->protocol.parameters_known = 0;
}

static void openrig_session_clear_pending_edits(OpenRigSession* session)
{
    memset(session->parameter_pending, 0, sizeof(session->parameter_pending));
    memset(session->block_enable_pending, 0, sizeof(session->block_enable_pending));
    memset(session->block_parameter_pending, 0, sizeof(session->block_parameter_pending));
}

static uint8_t openrig_session_edit_ready(uint8_t valid, uint32_t last_tx_ms, uint32_t now_ms)
{
    return !valid || ((now_ms - last_tx_ms) >= OPENRIG_SESSION_EDIT_INTERVAL_MS);
}

static void openrig_session_send_pending_edit(OpenRigSession* session, uint32_t now_ms,
                                               OpenRigSendFn send, void* context)
{
    uint8_t payload[3];

    for (uint8_t attempt = 0; attempt < OPENRIG_SESSION_EDIT_COUNT; attempt++)
    {
        uint8_t slot = (uint8_t)((session->edit_cursor + attempt) % OPENRIG_SESSION_EDIT_COUNT);

        if (slot < OPENRIG_SESSION_EDIT_PARAMETER_COUNT)
        {
            uint8_t parameter = (uint8_t)(OPENRIG_FIRST_PARAMETER_ID + slot);
            if (!session->parameter_pending[parameter] ||
                !openrig_session_edit_ready(session->parameter_last_tx_valid[parameter],
                                            session->parameter_last_tx_ms[parameter], now_ms))
                continue;

            payload[0] = parameter;
            payload[1] = session->protocol.parameters[parameter];
            if (openrig_session_send(session, now_ms, send, context, OPENRIG_CMD_SET_PARAM,
                                     payload, 2) != 0)
                return;
            session->parameter_pending[parameter] = 0;
            session->parameter_last_tx_ms[parameter] = now_ms;
            session->parameter_last_tx_valid[parameter] = 1;
            session->edit_cursor = (uint8_t)((slot + 1) % OPENRIG_SESSION_EDIT_COUNT);
            return;
        }

        slot = (uint8_t)(slot - OPENRIG_SESSION_EDIT_PARAMETER_COUNT);
        if (slot < OPENRIG_BLOCK_COUNT)
        {
            uint8_t block = slot;
            if (!session->block_enable_pending[block] ||
                !openrig_session_edit_ready(session->block_enable_last_tx_valid[block],
                                            session->block_enable_last_tx_ms[block], now_ms))
                continue;

            payload[0] = block;
            payload[1] = session->block_enable_value[block];
            if (openrig_session_send(session, now_ms, send, context, OPENRIG_CMD_BLOCK_SET_ENABLE,
                                     payload, 2) != 0)
                return;
            session->block_enable_pending[block] = 0;
            session->block_enable_last_tx_ms[block] = now_ms;
            session->block_enable_last_tx_valid[block] = 1;
            session->edit_cursor = (uint8_t)((OPENRIG_SESSION_EDIT_PARAMETER_COUNT + block + 1) %
                                             OPENRIG_SESSION_EDIT_COUNT);
            return;
        }

        slot = (uint8_t)(slot - OPENRIG_BLOCK_COUNT);
        {
            uint8_t block = (uint8_t)(slot / OPENRIG_BLOCK_PARAMETER_COUNT);
            uint8_t index = (uint8_t)(slot % OPENRIG_BLOCK_PARAMETER_COUNT);
            if (!session->block_parameter_pending[block][index] ||
                !openrig_session_edit_ready(session->block_parameter_last_tx_valid[block][index],
                                            session->block_parameter_last_tx_ms[block][index], now_ms))
                continue;

            payload[0] = block;
            payload[1] = index;
            payload[2] = session->block_parameter_value[block][index];
            if (openrig_session_send(session, now_ms, send, context, OPENRIG_CMD_BLOCK_SET_PARAM,
                                     payload, 3) != 0)
                return;
            session->block_parameter_pending[block][index] = 0;
            session->block_parameter_last_tx_ms[block][index] = now_ms;
            session->block_parameter_last_tx_valid[block][index] = 1;
            session->edit_cursor = (uint8_t)((OPENRIG_SESSION_EDIT_PARAMETER_COUNT +
                                              OPENRIG_BLOCK_COUNT + slot + 1) %
                                             OPENRIG_SESSION_EDIT_COUNT);
            return;
        }
    }
}

void openrig_session_init(OpenRigSession* session)
{
    memset(session, 0, sizeof(*session));
    openrig_protocol_state_init(&session->protocol);
    session->hello_status = OPENRIG_HELLO_NOT_STARTED;
}

uint8_t openrig_session_ready(const OpenRigSession* session)
{
    return session->protocol.hello_received && session->protocol.compatible;
}

void openrig_session_on_message(OpenRigSession* session, const uint8_t* message, size_t length)
{
    uint8_t shown_slot = session->protocol.active_slot;
    uint8_t tuner_was_valid = session->protocol.parameter_valid[OPENRIG_TUNER_PARAMETER_ID];
    uint8_t tuner_before = session->protocol.parameters[OPENRIG_TUNER_PARAMETER_ID];
    uint8_t command;

    if (openrig_protocol_parse(&session->protocol, message, length) != OPENRIG_PARSE_OK)
        return;

    session->received_count++;
    command = message[4];

    switch (command)
    {
        case OPENRIG_CMD_HELLO_REPLY:
            session->hello_status = session->protocol.compatible ?
                                    OPENRIG_HELLO_OK : OPENRIG_HELLO_INCOMPATIBLE;
            break;

        case OPENRIG_CMD_PRESET:
            // The pedal changed preset itself; never override it with an older request.
            session->select_pending = 0;
            session->select_state = OPENRIG_SELECT_IDLE;
            openrig_session_clear_pending_edits(session);
            break;

        case OPENRIG_CMD_PRESETS:
            if (openrig_session_selecting(session))
                session->protocol.active_slot = shown_slot;
            if (session->early_steps != 0)
            {
                int8_t steps = session->early_steps;

                session->early_steps = 0;
                for (; steps > 0; steps--)
                    openrig_session_step_preset_wrap(session, 1, session->early_wrap);
                for (; steps < 0; steps++)
                    openrig_session_step_preset_wrap(session, -1, session->early_wrap);
            }
            break;

        case OPENRIG_CMD_BLOCKS:
        {
            uint8_t slot = session->protocol.active_slot;

            if (!openrig_session_selecting(session))
                break;
            if (!session->select_pending && (slot == session->select_slot))
            {
                session->select_state = OPENRIG_SELECT_IDLE;
            }
            else if (!session->select_pending && (session->select_state == OPENRIG_SELECT_CHECK))
            {
                // It really plays another one. Ask again, and in the end show what plays.
                if (session->select_tries < OPENRIG_SESSION_SELECT_TRIES)
                {
                    session->select_pending = 1;
                    openrig_session_show_slot(session, session->select_slot);
                }
                else
                {
                    session->select_state = OPENRIG_SELECT_IDLE;
                    session->params_get_pending = 1;
                }
            }
            else
            {
                // the late answer to an earlier change
                openrig_session_show_slot(session, session->select_slot);
            }
        } break;

        case OPENRIG_CMD_ERROR:
            if (session->protocol.error_code != OPENRIG_ERROR_BUSY)
                break;
            if (session->protocol.error_command == OPENRIG_CMD_SELECT_PRESET)
            {
                if (session->select_state == OPENRIG_SELECT_SENT)
                    session->select_state = OPENRIG_SELECT_REFUSED;
            }
            else if ((session->protocol.error_command == OPENRIG_CMD_SET_PARAM) ||
                     (session->protocol.error_command == OPENRIG_CMD_BLOCK_SET_PARAM) ||
                     (session->protocol.error_command == OPENRIG_CMD_BLOCK_SET_ENABLE))
            {
                // the edit was not made: read back what the pedal has
                session->blocks_get_pending = (session->protocol.features & OPENRIG_FEATURE_BLOCKS) != 0;
                session->params_get_pending = 1;
            }
            break;

        case OPENRIG_CMD_METERS:
            session->clip_in_seen |= session->protocol.meter_in >= CLIP_LEVEL_IN;
            // the limiter holds the output below the point where it clips
            session->clip_out_seen |= (session->protocol.meter_out >= CLIP_LEVEL_OUT) &&
                                      (session->protocol.parameters[PARAMETER_LIMITER] < 64);
            break;

        case OPENRIG_CMD_PARAM:
        case OPENRIG_CMD_PARAMS:
        {
            uint8_t tuner_now = session->protocol.parameters[OPENRIG_TUNER_PARAMETER_ID];

            // Follow a tuner toggled on the pedal (its own 3-second hold) so the screen matches.
            if (session->protocol.parameter_valid[OPENRIG_TUNER_PARAMETER_ID] &&
                (!tuner_was_valid || (tuner_now != tuner_before)) &&
                !session->tuner_change_pending)
            {
                uint8_t on = tuner_now >= 64;
                if (on != session->tuner_on)
                {
                    session->tuner_on = on;
                    session->subscribe_pending = 1;
                }
            }
        } break;

        case OPENRIG_CMD_TUNER:
            if (!session->protocol.tuner_active && session->tuner_on && !session->tuner_change_pending)
            {
                session->tuner_on = 0;
                session->subscribe_pending = 1;
            }
            break;

        default:
            break;
    }
}

enum OpenRigPulseState
{
    PULSE_IDLE,
    PULSE_PRESS,
    PULSE_RELEASE,
};

static void openrig_session_send_pulse(OpenRigSession* session, uint32_t now_ms, OpenRigSendFn send, void* context)
{
    uint8_t payload[2] = { session->pulse_parameter, (session->pulse_state == PULSE_PRESS) ? 127 : 0 };

    if ((session->pulse_state == PULSE_IDLE) ||
        ((session->pulse_state == PULSE_RELEASE) && ((now_ms - session->pulse_ms) < OPENRIG_SESSION_PULSE_MS)))
        return;
    if (openrig_session_send(session, now_ms, send, context, OPENRIG_CMD_SET_PARAM, payload, 2) != 0)
        return;
    session->pulse_ms = now_ms;
    session->pulse_state = (session->pulse_state == PULSE_PRESS) ? PULSE_RELEASE : PULSE_IDLE;
}

static void openrig_session_hold_clip(uint8_t* seen, uint8_t* shown, uint32_t* since, uint32_t now_ms)
{
    if (*seen)
    {
        *seen = 0;
        *shown = 1;
        *since = now_ms;
    }
    else if (*shown && ((now_ms - *since) >= OPENRIG_SESSION_CLIP_HOLD_MS))
    {
        *shown = 0;
    }
}

// Makes sure that the preset on the screen is the one that plays
static void openrig_session_follow_select(OpenRigSession* session, uint32_t now_ms)
{
    uint32_t waited = now_ms - session->select_ms;

    if (session->select_pending)
        return;

    switch (session->select_state)
    {
        case OPENRIG_SELECT_REFUSED:
            if (waited < OPENRIG_SESSION_SELECT_RETRY_MS)
                break;
            if (session->select_tries < OPENRIG_SESSION_SELECT_TRIES)
            {
                session->select_pending = 1;
                break;
            }
            session->select_state = OPENRIG_SELECT_CHECK;
            session->select_ms = now_ms;
            session->blocks_get_pending = 1;
            break;

        case OPENRIG_SELECT_SENT:
        case OPENRIG_SELECT_CHECK:
            if (waited < OPENRIG_SESSION_SELECT_TIMEOUT_MS)
                break;
            session->select_state = OPENRIG_SELECT_CHECK;
            session->select_ms = now_ms;
            session->blocks_get_pending = 1;
            break;

        default:
            break;
    }
}

// An answer can get lost. Without this the screen would wait for it forever.
static void openrig_session_resync(OpenRigSession* session, uint32_t now_ms)
{
    uint8_t has_blocks = (session->protocol.features & OPENRIG_FEATURE_BLOCKS) != 0;

    if (openrig_session_selecting(session) ||
        ((session->protocol.blocks_known || !has_blocks) && session->protocol.parameters_known))
    {
        session->resync_ms = now_ms;
    }
    else if ((now_ms - session->resync_ms) >= OPENRIG_SESSION_RESYNC_MS)
    {
        session->resync_ms = now_ms;
        if (has_blocks && !session->protocol.blocks_known)
            session->blocks_get_pending = 1;
        if (!session->protocol.parameters_known)
            session->params_get_pending = 1;
    }
}

void openrig_session_tick(OpenRigSession* session, uint32_t now_ms, OpenRigSendFn send, void* context)
{
    uint8_t payload[5 + sizeof(controller_name) - 1];

    if (!session->protocol.hello_received)
    {
        if (!session->hello_sent || ((now_ms - session->hello_sent_ms) >= OPENRIG_SESSION_HELLO_RETRY_MS))
        {
            payload[0] = OPENRIG_PROTOCOL_MAJOR;
            payload[1] = OPENRIG_PROTOCOL_MINOR;
            payload[2] = OPENRIG_CONTROLLER_ROLE;
            payload[3] = 0;
            payload[4] = sizeof(controller_name) - 1;
            memcpy(&payload[5], controller_name, sizeof(controller_name) - 1);

            if (openrig_session_send(session, now_ms, send, context, OPENRIG_CMD_HELLO,
                                     payload, sizeof(payload)) == 0)
            {
                if (!session->hello_sent)
                    session->hello_status = OPENRIG_HELLO_WAITING;
                session->hello_sent = 1;
                session->hello_sent_ms = now_ms;
            }
        }
        else if ((now_ms - session->hello_sent_ms) >= OPENRIG_SESSION_HELLO_TIMEOUT_MS)
        {
            session->hello_status = OPENRIG_HELLO_TIMEOUT;
        }
        session->resync_ms = now_ms;
        return;
    }

    if (!session->protocol.compatible)
        return;

    openrig_session_hold_clip(&session->clip_in_seen, &session->clip_in, &session->clip_in_ms, now_ms);
    openrig_session_hold_clip(&session->clip_out_seen, &session->clip_out, &session->clip_out_ms, now_ms);
    openrig_session_follow_select(session, now_ms);
    openrig_session_resync(session, now_ms);

    if (!session->presets_requested ||
        (!session->protocol.presets_known && ((now_ms - session->presets_sent_ms) >= OPENRIG_SESSION_RESYNC_MS)))
    {
        if (openrig_session_send(session, now_ms, send, context, OPENRIG_CMD_PRESETS_GET, NULL, 0) == 0)
        {
            session->presets_requested = 1;
            session->presets_sent_ms = now_ms;
        }
    }

    if (session->select_pending)
    {
        payload[0] = session->select_slot;
        if (openrig_session_send(session, now_ms, send, context, OPENRIG_CMD_SELECT_PRESET, payload, 1) == 0)
        {
            session->select_pending = 0;
            session->select_tries++;
            session->select_ms = now_ms;
            // without BLOCKS there is nothing to check it with
            session->select_state = (session->protocol.features & OPENRIG_FEATURE_BLOCKS) ?
                                    OPENRIG_SELECT_SENT : OPENRIG_SELECT_IDLE;
        }
    }

    if (session->blocks_get_pending)
    {
        if (openrig_session_send(session, now_ms, send, context, OPENRIG_CMD_BLOCKS_GET, NULL, 0) == 0)
            session->blocks_get_pending = 0;
    }
    if (session->params_get_pending)
    {
        if (openrig_session_send(session, now_ms, send, context, OPENRIG_CMD_PARAMS_GET, NULL, 0) == 0)
            session->params_get_pending = 0;
    }

    if (session->tuner_change_pending)
    {
        payload[0] = OPENRIG_TUNER_PARAMETER_ID;
        payload[1] = session->tuner_on ? 127 : 0;
        if (openrig_session_send(session, now_ms, send, context, OPENRIG_CMD_SET_PARAM, payload, 2) == 0)
        {
            session->tuner_change_pending = 0;
            session->subscribe_pending = 1;
        }
    }

    if (session->subscribe_pending ||
        ((openrig_session_streams(session) != 0) && ((now_ms - session->last_tx_ms) >= OPENRIG_SESSION_KEEPALIVE_MS)))
    {
        payload[0] = openrig_session_streams(session);
        if (openrig_session_send(session, now_ms, send, context, OPENRIG_CMD_SUBSCRIBE, payload, 1) == 0)
            session->subscribe_pending = 0;
    }

    if (session->looper_queued > 0)
    {
        if (openrig_session_send(session, now_ms, send, context, OPENRIG_CMD_LOOPER,
                                 session->looper_queue[0], 3) == 0)
        {
            session->looper_queued--;
            memmove(session->looper_queue[0], session->looper_queue[1],
                    session->looper_queued * sizeof(session->looper_queue[0]));
        }
    }

    openrig_session_send_pulse(session, now_ms, send, context);
    openrig_session_send_pending_edit(session, now_ms, send, context);
}

void openrig_session_step_preset(OpenRigSession* session, int delta)
{
    openrig_session_step_preset_wrap(session, delta, 1);
}

void openrig_session_step_preset_wrap(OpenRigSession* session, int delta, uint8_t wrap)
{
    uint8_t current;

    if (!openrig_session_ready(session) || (delta == 0))
        return;

    // Without the list an empty slot could be chosen, so the press waits for it
    if (!session->protocol.presets_known)
    {
        if ((session->early_steps > -OPENRIG_PRESET_COUNT) && (session->early_steps < OPENRIG_PRESET_COUNT))
            session->early_steps += (delta > 0) ? 1 : -1;
        session->early_wrap = wrap;
        return;
    }

    current = openrig_session_selecting(session) ? session->select_slot : session->protocol.active_slot;
    if (current >= OPENRIG_PRESET_COUNT)
        current = 0;

    for (uint8_t attempts = 0; attempts < OPENRIG_PRESET_COUNT; attempts++)
    {
        int next = (int)current + ((delta > 0) ? 1 : -1);
        if (!wrap && ((next < 0) || (next >= OPENRIG_PRESET_COUNT)))
            return;
        if (next < 0)
            next += OPENRIG_PRESET_COUNT;
        else if (next >= OPENRIG_PRESET_COUNT)
            next -= OPENRIG_PRESET_COUNT;
        current = (uint8_t)next;

        if ((session->protocol.preset[current].flags & 1U) != 0)
        {
            openrig_session_select_preset(session, current);
            return;
        }
    }
}

void openrig_session_select_preset(OpenRigSession* session, uint8_t slot)
{
    if (!openrig_session_ready(session) || (slot >= OPENRIG_PRESET_COUNT))
        return;
    if (session->protocol.preset_count > 0 &&
        ((session->protocol.preset[slot].flags & 1U) == 0))
        return;
    if ((slot == session->protocol.active_slot) && !openrig_session_selecting(session))
        return;
    if (openrig_session_selecting(session) && (slot == session->select_slot))
        return;

    // Controller actions are not echoed, so reflect the selection locally.
    openrig_session_clear_pending_edits(session);
    openrig_session_show_slot(session, slot);
    session->select_slot = slot;
    session->select_tries = 0;
    session->select_pending = 1;
}

void openrig_session_request_blocks(OpenRigSession* session)
{
    if (openrig_session_ready(session) && (session->protocol.features & OPENRIG_FEATURE_BLOCKS))
        session->blocks_get_pending = 1;
}

void openrig_session_request_parameters(OpenRigSession* session)
{
    if (openrig_session_ready(session))
        session->params_get_pending = 1;
}

void openrig_session_set_parameter(OpenRigSession* session, uint8_t parameter, uint8_t value)
{
    if (!openrig_session_ready(session) || (parameter < OPENRIG_FIRST_PARAMETER_ID) ||
        (parameter > OPENRIG_LAST_PARAMETER_ID) || (value > 127))
        return;

    session->protocol.parameters[parameter] = value;
    session->protocol.parameter_valid[parameter] = 1;
    session->parameter_pending[parameter] = 1;
}

void openrig_session_pulse_parameter(OpenRigSession* session, uint8_t parameter)
{
    if (!openrig_session_ready(session) || (parameter < OPENRIG_FIRST_PARAMETER_ID) ||
        (parameter > OPENRIG_LAST_PARAMETER_ID) || (session->pulse_state != PULSE_IDLE))
        return;
    session->pulse_parameter = parameter;
    session->pulse_state = PULSE_PRESS;
}

void openrig_session_set_block_enabled(OpenRigSession* session, uint8_t block, uint8_t enabled)
{
    if (!openrig_session_ready(session) || (block >= OPENRIG_BLOCK_COUNT) ||
        !session->protocol.blocks_known)
        return;

    enabled = enabled ? 1 : 0;
    if (enabled)
        session->protocol.block[block].flags |= 1U;
    else
        session->protocol.block[block].flags &= (uint8_t)~1U;
    session->block_enable_value[block] = enabled;
    session->block_enable_pending[block] = 1;
}

void openrig_session_toggle_block_enabled(OpenRigSession* session, uint8_t block)
{
    uint8_t enabled;

    if (!openrig_session_ready(session) || (block >= OPENRIG_BLOCK_COUNT) ||
        !session->protocol.blocks_known)
        return;

    enabled = ((session->protocol.block[block].flags & 1U) == 0);
    openrig_session_set_block_enabled(session, block, enabled);
}

void openrig_session_set_block_parameter(OpenRigSession* session, uint8_t block, uint8_t index,
                                          uint8_t value)
{
    if (!openrig_session_ready(session) || (block >= OPENRIG_BLOCK_COUNT) ||
        (index >= OPENRIG_BLOCK_PARAMETER_COUNT) || (value > 127) ||
        !session->protocol.blocks_known)
        return;

    session->protocol.block[block].parameter[index] = value;
    session->block_parameter_value[block][index] = value;
    session->block_parameter_pending[block][index] = 1;
}

void openrig_session_set_tuner(OpenRigSession* session, uint8_t enabled)
{
    if (!openrig_session_ready(session))
        return;

    enabled = enabled ? 1 : 0;
    if (enabled == session->tuner_on && !session->tuner_change_pending)
        return;

    session->tuner_on = enabled;
    session->tuner_change_pending = 1;
    if (!enabled)
        session->protocol.tuner_active = 0;
}

void openrig_session_set_meters(OpenRigSession* session, uint8_t on)
{
    if (!openrig_session_ready(session) || !(session->protocol.features & OPENRIG_FEATURE_METERS))
        return;

    on = on ? 1 : 0;
    if (on == session->meters_on)
        return;
    session->meters_on = on;
    session->subscribe_pending = 1;
}

void openrig_session_set_looper_view(OpenRigSession* session, uint8_t open)
{
    if (!openrig_session_ready(session) || !(session->protocol.features & OPENRIG_FEATURE_LOOPER))
        return;

    open = open ? 1 : 0;
    if (open == session->looper_view)
        return;

    session->looper_view = open;
    session->subscribe_pending = 1;
    if (open)
        openrig_session_looper(session, OPENRIG_LOOPER_REQUEST, 0, 0);
}

void openrig_session_looper(OpenRigSession* session, uint8_t op, uint8_t loop, uint8_t value)
{
    if (!openrig_session_ready(session) || !(session->protocol.features & OPENRIG_FEATURE_LOOPER) ||
        (op > 127) || (loop > 127) || (value > 127))
        return;

    if (op == OPENRIG_LOOPER_LEVEL)
    {
        if (loop >= OPENRIG_LOOP_COUNT)
            return;
        session->protocol.looper.level[loop] = value;

        // a knob being turned: only the newest value matters
        for (uint8_t index = 0; index < session->looper_queued; index++)
        {
            if ((session->looper_queue[index][0] == op) && (session->looper_queue[index][1] == loop))
            {
                session->looper_queue[index][2] = value;
                return;
            }
        }
    }

    if (session->looper_queued >= OPENRIG_SESSION_LOOPER_QUEUE)
        return;

    session->looper_queue[session->looper_queued][0] = op;
    session->looper_queue[session->looper_queued][1] = loop;
    session->looper_queue[session->looper_queued][2] = value;
    session->looper_queued++;
}
