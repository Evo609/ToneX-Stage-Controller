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

#ifndef _OPENRIG_CATALOG_H
#define _OPENRIG_CATALOG_H

#include <stddef.h>
#include <stdint.h>

#include "sdkconfig.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uint8_t category;
    uint8_t model;
    const char* name;
    const char* parameter[4];
    uint8_t parameter_used_mask;
} OpenRigCatalogModel;

const OpenRigCatalogModel* openrig_catalog_find_model(uint8_t category, uint8_t model);

#if CONFIG_TONEX_CONTROLLER_IK_STAGE
// The editor of the app: every model of a block and all of its parameters.
// id is the number of /stage/state and of "p id value"; source the parameter in the table of the pedal.
typedef struct
{
    uint8_t id;
    uint8_t source;
    const char* name;
    const char* unit;
} TonexEditorParam;

typedef struct
{
    uint8_t index;
    const char* name;
    uint8_t count;
    const TonexEditorParam* params;
} TonexEditorModel;

typedef struct
{
    const char* key;            // gate, comp, eq, mod, delay, reverb, amp, cab
    uint8_t category;           // as in the blocks of /stage/state
    uint8_t enable_id;          // 0: always on
    uint8_t position_id;        // pre or post the amp; 0: fixed
    uint8_t model_id;           // the parameter that chooses the model; 0: one model
    uint8_t model_count;
    const TonexEditorModel* models;
} TonexEditorCategory;

const TonexEditorCategory* tonex_editor_categories(uint8_t* count);
#endif
const char* openrig_catalog_category_name(uint8_t category);
const char* openrig_catalog_block_slot(uint8_t id);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
