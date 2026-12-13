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

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../source/main/openrig_protocol.h"
#include "../source/main/openrig_catalog.h"

typedef struct
{
    OpenRigProtocolState state;
    uint32_t message_count;
} ParserContext;

static void parse_message(const uint8_t* message, size_t length, void* arg)
{
    ParserContext* context = arg;
    assert(openrig_protocol_parse(&context->state, message, length) == OPENRIG_PARSE_OK);
    context->message_count++;
}

static void test_frame_and_reassembly(void)
{
    static const uint8_t hello_payload[] =
    {
        1, 0, 0, 1, 3, 46, 16, 2, 14, 0x1F, 0, 1, 0x10
    };
    uint8_t sysex[64];
    uint8_t usb[128];
    size_t sysex_length;
    size_t usb_length;
    OpenRigSysexReassembler reassembler;
    ParserContext parser;

    openrig_reassembler_init(&reassembler);
    openrig_protocol_state_init(&parser.state);
    parser.message_count = 0;

    sysex_length = openrig_protocol_build_sysex(sysex, sizeof(sysex),
                                                 OPENRIG_CMD_HELLO_REPLY,
                                                 hello_payload, sizeof(hello_payload));
    assert(sysex_length == (sizeof(hello_payload) + 6));
    usb_length = openrig_protocol_encode_usb_midi(usb, sizeof(usb), sysex, sysex_length);
    assert((usb_length % 4) == 0);
    assert(openrig_reassembler_feed(&reassembler, usb, 8, parse_message, &parser) == 0);
    assert(openrig_reassembler_feed(&reassembler, &usb[8], usb_length - 8,
                                    parse_message, &parser) == 1);
    assert(parser.message_count == 1);
    assert(parser.state.hello_received);
    assert(parser.state.compatible);
    assert(parser.state.active_slot == 2);
    assert(parser.state.features == 0x1F);
}

static void test_state_messages(void)
{
    OpenRigProtocolState state;
    uint8_t message[360];
    size_t length;
    const uint8_t params[] = { 14, 5, 10, 20, 30, 40, 50, 0x7F };
    const uint8_t preset[] =
    {
        1, 2,
        1, 4, 'T', 'e', 's', 't',
        1, 3, 'N', 'e', 'w'
    };
    const uint8_t blocks[] =
    {
        1, 14,
        0, 3, 1, 0, 1, 2, 3, 4,
        1, 1, 2, 3, 5, 6, 7, 8,
        2, 1, 3, 0, 9, 10, 11, 12,
        3, 3, 32, 0, 13, 14, 15, 16,
        4, 3, 32, 1, 17, 18, 19, 20,
        5, 1, 4, 0, 21, 22, 23, 24,
        6, 1, 6, 0, 25, 26, 27, 28,
        7, 1, 9, 0, 29, 30, 31, 32,
        8, 1, 10, 0, 33, 34, 35, 36,
        9, 1, 8, 0, 37, 38, 39, 40,
        10, 1, 5, 0, 41, 42, 43, 44,
        11, 1, 7, 0, 45, 46, 47, 48,
        12, 3, 33, 0, 49, 50, 51, 52,
        13, 3, 33, 1, 53, 54, 55, 56
    };
    static const uint8_t tuner[] = { 1, 69, 70, 1 };

    openrig_protocol_state_init(&state);
    length = openrig_protocol_build_sysex(message, sizeof(message), OPENRIG_CMD_PARAMS,
                                          params, sizeof(params));
    assert(openrig_protocol_parse(&state, message, length) == OPENRIG_PARSE_OK);
    assert(state.parameters[14] == 10);
    assert(state.parameters[18] == 50);

    length = openrig_protocol_build_sysex(message, sizeof(message), OPENRIG_CMD_PRESETS,
                                          preset, sizeof(preset));
    assert(openrig_protocol_parse(&state, message, length) == OPENRIG_PARSE_OK);
    assert(strcmp(state.preset[0].name, "Test") == 0);
    assert(strcmp(state.preset[1].name, "New") == 0);
    assert(state.active_slot == 1);

    length = openrig_protocol_build_sysex(message, sizeof(message), OPENRIG_CMD_BLOCKS,
                                          blocks, sizeof(blocks));
    assert(openrig_protocol_parse(&state, message, length) == OPENRIG_PARSE_OK);
    assert(state.block[13].category == 33);
    assert(state.block[13].parameter[3] == 56);

    length = openrig_protocol_build_sysex(message, sizeof(message), OPENRIG_CMD_TUNER,
                                          tuner, sizeof(tuner));
    assert(openrig_protocol_parse(&state, message, length) == OPENRIG_PARSE_OK);
    assert(state.tuner_note == 69);
    assert(state.tuner_cents == 6);
    assert(state.tuner_locked == 1);

    /* Minor-version extension bytes are ignored. */
    message[length - 1] = 0x01;
    message[length] = 0xF7;
    assert(openrig_protocol_parse(&state, message, length + 1) == OPENRIG_PARSE_OK);
}

static void test_invalid_and_non_openrig_messages(void)
{
    OpenRigProtocolState state;
    static const uint8_t not_openrig[] = { 0xF0, 0x43, 0x10, 0x20, 0x00, 0xF7 };
    static const uint8_t truncated[] =
    {
        0xF0, 0x7D, 0x4E, 0x32, OPENRIG_CMD_HELLO_REPLY, 1, 0, 0xF7
    };

    openrig_protocol_state_init(&state);
    assert(openrig_protocol_parse(&state, not_openrig, sizeof(not_openrig)) == OPENRIG_PARSE_IGNORED);
    assert(openrig_protocol_parse(&state, truncated, sizeof(truncated)) == OPENRIG_PARSE_TRUNCATED);
    assert(state.parse_error_count == 1);
}

static void test_catalog_labels(void)
{
    const OpenRigCatalogModel* model = openrig_catalog_find_model(4, 0);
    assert(model != NULL);
    assert(strcmp(model->name, "3-Band Amp Stack") == 0);
    assert(strcmp(model->parameter[0], "Bass") == 0);
    assert(strcmp(model->parameter[3], "Presence") == 0);
    assert(strcmp(openrig_catalog_block_slot(3), "Amp 1") == 0);
    assert(strcmp(openrig_catalog_category_name(32), "Amp") == 0);
}

int main(void)
{
    test_frame_and_reassembly();
    test_state_messages();
    test_invalid_and_non_openrig_messages();
    test_catalog_labels();
    puts("openrig_protocol_test: ok");
    return 0;
}
