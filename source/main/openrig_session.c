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

#include "openrig_session.h"

#include <string.h>

static const uint8_t controller_name[] = "Polar Max V1";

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
    return session->tuner_on ? OPENRIG_STREAM_TUNER : 0;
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
        return;
    }

    if (!session->protocol.compatible)
        return;

    if (!session->presets_requested)
    {
        if (openrig_session_send(session, now_ms, send, context, OPENRIG_CMD_PRESETS_GET, NULL, 0) == 0)
            session->presets_requested = 1;
    }

    if (session->select_pending)
    {
        payload[0] = session->select_slot;
        if (openrig_session_send(session, now_ms, send, context, OPENRIG_CMD_SELECT_PRESET, payload, 1) == 0)
            session->select_pending = 0;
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
        (session->tuner_on && ((now_ms - session->last_tx_ms) >= OPENRIG_SESSION_KEEPALIVE_MS)))
    {
        payload[0] = openrig_session_streams(session);
        if (openrig_session_send(session, now_ms, send, context, OPENRIG_CMD_SUBSCRIBE, payload, 1) == 0)
            session->subscribe_pending = 0;
    }
}

void openrig_session_step_preset(OpenRigSession* session, int delta)
{
    uint8_t current;
    uint8_t known = session->protocol.preset_count > 0;

    if (!openrig_session_ready(session) || (delta == 0))
        return;

    current = session->select_pending ? session->select_slot : session->protocol.active_slot;
    if (current >= OPENRIG_PRESET_COUNT)
        current = 0;

    for (uint8_t attempts = 0; attempts < OPENRIG_PRESET_COUNT; attempts++)
    {
        int next = (int)current + ((delta > 0) ? 1 : -1);
        if (next < 0)
            next += OPENRIG_PRESET_COUNT;
        else if (next >= OPENRIG_PRESET_COUNT)
            next -= OPENRIG_PRESET_COUNT;
        current = (uint8_t)next;

        if (!known || ((session->protocol.preset[current].flags & 1U) != 0))
        {
            if (current == session->protocol.active_slot && !session->select_pending)
                return;

            // Controller actions are not echoed, so reflect the selection locally.
            session->protocol.active_slot = current;
            session->select_slot = current;
            session->select_pending = 1;
            return;
        }
    }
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
